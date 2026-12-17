#include <lvgl.h>
#include <Arduino_GFX_Library.h>
#include "TAMC_GT911.h"

#include "display.h"
#include "storage/preferences.h"
#include "appearance/appearance.h"
#include "appearance/noted_logo.h"
#include "communication/espnow.h"

#include <Arduino.h>
#include <stdio.h>
#include <string.h>

// Jingcai ESP32-8048S070C display and touch configuration.
// #define TFT_BL 2
#define TOUCH_GT911_SCL 20
#define TOUCH_GT911_SDA 19
#define TOUCH_GT911_INT -1
#define TOUCH_GT911_RST 38
#define TOUCH_MAP_X1 800
#define TOUCH_MAP_X2 0
#define TOUCH_MAP_Y1 480
#define TOUCH_MAP_Y2 0
#define GFX_BL 2

static TAMC_GT911 ts(
    TOUCH_GT911_SDA, TOUCH_GT911_SCL,
    TOUCH_GT911_INT, TOUCH_GT911_RST,
    max(TOUCH_MAP_X1, TOUCH_MAP_X2),
    max(TOUCH_MAP_Y1, TOUCH_MAP_Y2));

static Arduino_ESP32RGBPanel rgbpanel(
    41, 40, 39, 42,
    14, 21, 47, 48, 45,
    9, 46, 3, 8, 16, 1,
    15, 7, 6, 5, 4,
    0, 20, 30, 16,
    0, 22, 13, 10,
    true);

static Arduino_RGB_Display gfx(800, 480, &rgbpanel, 0, true);

static uint32_t screenWidth;
static uint32_t screenHeight;
static uint32_t bufSize;
static lv_display_t *disp = nullptr;
static lv_color_t *disp_draw_buf = nullptr;
static bool display_ready = false;

static uint32_t millis_cb(void) {
    return millis();
}

static void my_disp_flush(
    lv_display_t *display,
    const lv_area_t *area,
    uint8_t *px_map
) {
#ifndef DIRECT_MODE
    uint32_t w = lv_area_get_width(area);
    uint32_t h = lv_area_get_height(area);
    gfx.draw16bitRGBBitmap(
        area->x1, area->y1,
        (uint16_t *)px_map,
        w, h
    );
#endif
    lv_disp_flush_ready(display);
}

static void my_touchpad_read(
    lv_indev_t *indev,
    lv_indev_data_t *data
) {
    (void)indev;
    ts.read();

    if (ts.isTouched) {
        for (int i = 0; i < ts.touches; i++) {
            if (i == 0) {
                data->state = LV_INDEV_STATE_PRESSED;
                data->point.x = ts.points[i].x;
                data->point.y = ts.points[i].y;
            }
        }
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

static bool setup_display_hardware() {
    gfx.begin();
    gfx.fillScreen(0x000000);

#ifdef GFX_BL
    pinMode(GFX_BL, OUTPUT);
    digitalWrite(GFX_BL, HIGH);
#endif

    ts.begin();
    ts.setRotation(1);

    lv_init();
    lv_tick_set_cb(millis_cb);

    screenWidth = gfx.width();
    screenHeight = gfx.height();

#ifdef DIRECT_MODE
    bufSize = screenWidth * screenHeight;
#else
    bufSize = screenWidth * 40;
#endif

    disp_draw_buf = (lv_color_t *)malloc(bufSize * 2);

    if (!disp_draw_buf) {
        Serial.println("Failed to allocate display buffer!");
        return false;
    }

    disp = lv_display_create(screenWidth, screenHeight);
    lv_display_set_flush_cb(disp, my_disp_flush);
    lv_display_set_buffers(
        disp,
        disp_draw_buf,
        NULL,
        bufSize * 2,
        LV_DISPLAY_RENDER_MODE_PARTIAL
    );

    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, my_touchpad_read);

    Serial.println("Display setup complete.");
    return true;
}

enum Page {
    PAGE_HOME,
    PAGE_ACTIVITY,
    PAGE_SETTINGS,
    PAGE_DETAIL,
    PAGE_WIFI,
    PAGE_DOCKING_STATIONS
};

enum Station {
    ST_MILO,
    ST_MAIL,
    ST_BOTTLES,
    ST_TRASH
};

enum ActivityFilter {
    FILTER_ALL,
    FILTER_HOME,
    FILTER_MILO
};

static Page page = PAGE_HOME;
static Station detail = ST_MILO;
static ActivityFilter activity_filter = FILTER_ALL;

static bool notifications = true;
static bool mail_collected = false;
static bool bottles_returned = false;
static bool milo_fed = true;
static bool milo_walked = true;

static bool gft_shown = true;
static bool pmd_shown = true;
static bool rest_shown = true;
static bool paper_shown = false;
static bool gft_outside = false;

static bool station_enabled[4] = {
    true, true, true, true
};

static int member_count = 1;
static int activity_count = 0;

static char latest_event[96] = "Mail has arrived";
static char latest_detail[96] = "Mailbox opened - Front garden";
static char latest_time[24] = "10:42 AM";

static int days_until_collection = 6;

static int station_battery[4] = {
    92, 48, 76, 35
};

// Accent colours remain part of the display's UI palette.
static const lv_color_t C_ROSE = lv_color_hex(0x7D5267);
static const lv_color_t C_SAGE = lv_color_hex(0x3F6247);
static const lv_color_t C_LILAC = lv_color_hex(0x7D5267);
static const lv_color_t C_AMBER = lv_color_hex(0x9E6720);
static const lv_color_t C_RED = lv_color_hex(0xB84A39);

static void render();
static void render_wifi(lv_obj_t *root);

#define MAX_ACTIVITIES 20

struct ActivityEntry {
    char time[20];
    char event[64];
    char detail[100];
    char date[20];
    int category;
};

static ActivityEntry activities[MAX_ACTIVITIES];

static void add_activity(
    const char *time,
    const char *event,
    const char *detail,
    const char *date,
    int category
) {
    int last = activity_count;

    if (last >= MAX_ACTIVITIES) {
        last = MAX_ACTIVITIES - 1;
    } else {
        activity_count++;
    }

    for (int i = last; i > 0; i--) {
        activities[i] = activities[i - 1];
    }

    snprintf(
        activities[0].time,
        sizeof(activities[0].time),
        "%s", time
    );

    snprintf(
        activities[0].event,
        sizeof(activities[0].event),
        "%s", event
    );

    snprintf(
        activities[0].detail,
        sizeof(activities[0].detail),
        "%s", detail
    );

    snprintf(
        activities[0].date,
        sizeof(activities[0].date),
        "%s", date
    );

    activities[0].category = category;
}

// Activity text is translated before being stored.
// Category is passed separately so language changes cannot affect filtering.
static void record_event(
    TextId event_id,
    TextId detail_id,
    int category
) {
    const char *event = getText(event_id);
    const char *event_detail = getText(detail_id);
    const char *time = getText(TXT_JUST_NOW);

    snprintf(
        latest_event,
        sizeof(latest_event),
        "%s", event
    );

    snprintf(
        latest_detail,
        sizeof(latest_detail),
        "%s", event_detail
    );

    snprintf(
        latest_time,
        sizeof(latest_time),
        "%s", time
    );

    add_activity(
        time,
        event,
        event_detail,
        "TODAY",
        category
    );
}

static void init_demo_activity() {
    if (activity_count > 0) return;

    add_activity(
        "Yesterday",
        "Bins emptied",
        "General waste - Yesterday",
        "YESTERDAY",
        FILTER_HOME
    );

    add_activity(
        "7:45 AM",
        "A good morning walk",
        "32-minute walk - Leash docking station",
        "TODAY",
        FILTER_MILO
    );

    add_activity(
        "8:30 AM",
        "Breakfast for Milo",
        "Food bowl refilled - Kitchen",
        "TODAY",
        FILTER_MILO
    );

    add_activity(
        "9:00 AM",
        "Home status updated",
        "Household activity recorded",
        "TODAY",
        FILTER_HOME
    );
}

// --------------------------------------------------
// Basic UI helpers
// --------------------------------------------------

static void label(
    lv_obj_t *p,
    const char *txt,
    int x,
    int y,
    lv_color_t color,
    bool bold = false
) {
    lv_obj_t *o = lv_label_create(p);
    lv_label_set_text(o, txt);
    lv_obj_set_pos(o, x, y);

    lv_obj_set_style_text_font(
        o,
        getFont(bold ? FONT_SUBTITLE : FONT_BODY),
        0
    );

    lv_obj_set_style_text_color(o, color, 0);
    lv_label_set_long_mode(o, LV_LABEL_LONG_DOT);
}

static void button_style(
    lv_obj_t *b,
    lv_color_t bg,
    lv_color_t fg
) {
    lv_obj_set_style_bg_color(b, bg, 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(b, 12, 0);
    lv_obj_set_style_border_width(b, 0, 0);
    lv_obj_set_style_text_color(b, fg, 0);
    lv_obj_set_style_pad_hor(b, 5, 0);
    lv_obj_set_style_pad_ver(b, 3, 0);
}

static void nav_event(lv_event_t *e);
static void action_event(lv_event_t *e);

static lv_obj_t *make_button(
    lv_obj_t *p,
    const char *txt,
    int x,
    int y,
    int w,
    int h,
    lv_color_t bg,
    lv_color_t fg,
    intptr_t id,
    lv_event_cb_t cb = action_event
) {
    lv_obj_t *b = lv_button_create(p);

    lv_obj_set_pos(b, x, y);
    lv_obj_set_size(b, w, h);

    button_style(b, bg, fg);

    lv_obj_add_event_cb(
        b,
        cb,
        LV_EVENT_CLICKED,
        (void *)id
    );

    lv_obj_t *t = lv_label_create(b);
    lv_label_set_text(t, txt);

    lv_obj_set_style_text_font(
        t,
        getFont(FONT_BODY),
        0
    );

    lv_obj_center(t);

    return b;
}

static lv_obj_t *make_card(
    lv_obj_t *p,
    int x,
    int y,
    int w,
    int h,
    const char *eyebrow,
    const char *title,
    const char *status,
    const char *sub,
    lv_color_t accent,
    lv_color_t background,
    intptr_t id,
    bool clickable = true
) {
    lv_obj_t *c = lv_obj_create(p);

    lv_obj_set_pos(c, x, y);
    lv_obj_set_size(c, w, h);

    lv_obj_remove_flag(c, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_set_style_bg_color(c, background, 0);
    lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(c, C_LINE, 0);
    lv_obj_set_style_border_width(c, 1, 0);
    lv_obj_set_style_radius(c, 17, 0);
    lv_obj_set_style_pad_all(c, 4, 0);

    label(c, eyebrow, 6, 8, C_MUTED);
    label(c, title, 6, 33, C_TEXT, true);
    label(c, status, 6, 62, accent, true);
    label(c, sub, 6, 90, C_MUTED);

    if (clickable) {
        lv_obj_add_flag(c, LV_OBJ_FLAG_CLICKABLE);

        lv_obj_add_event_cb(
            c,
            action_event,
            LV_EVENT_CLICKED,
            (void *)id
        );
    }

    return c;
}

// --------------------------------------------------
// Navigation and events
// --------------------------------------------------

static void header(lv_obj_t *root, const char *title) {
    lv_obj_t *bar = lv_obj_create(root);

    lv_obj_set_pos(bar, 0, 0);
    lv_obj_set_size(bar, 800, 66);

    lv_obj_remove_flag(bar, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_set_style_bg_color(bar, C_PANEL, 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(bar, 0, 0);
    lv_obj_set_style_radius(bar, 0, 0);

    lv_obj_t *logo = lv_image_create(bar);
    lv_image_set_src(logo, &noted_logo);
    lv_obj_set_size(logo, 48, 45);
    lv_image_set_scale(logo, 47);
    lv_obj_align(logo, LV_ALIGN_LEFT_MID, 12, 0);

    label(bar, getText(TXT_NOTED), 70, 0, C_ROSE_INK, true);
    label(bar, title, 70, 16, C_TEXT);

    make_button(
        bar, getText(TXT_HOME),
        472, -5, 86, 38,
        page == PAGE_HOME ? C_ROSE : C_BG,
        C_ROSE_INK,
        PAGE_HOME,
        nav_event
    );

    make_button(
        bar, getText(TXT_ACTIVITY),
        564, -5, 100, 38,
        page == PAGE_ACTIVITY ? C_ROSE : C_BG,
        C_ROSE_INK,
        PAGE_ACTIVITY,
        nav_event
    );

    make_button(
        bar, getText(TXT_SETTINGS),
        670, -5, 98, 38,
        page == PAGE_SETTINGS ? C_ROSE : C_BG,
        C_ROSE_INK,
        PAGE_SETTINGS,
        nav_event
    );
}

static void nav_event(lv_event_t *e) {
    page = (Page)(intptr_t)lv_event_get_user_data(e);
    render();
}

static void open_detail(Station s) {
    detail = s;
    page = PAGE_DETAIL;
    render();
}

static void action_event(lv_event_t *e) {
    intptr_t id = (intptr_t)lv_event_get_user_data(e);

    if (id >= 100 && id <= 103) {
        open_detail((Station)(id - 100));
        return;
    }

    switch (id) {
        case 1:
            mail_collected = true;
            record_event(
                TXT_MAIL_COLLECTED,
                TXT_MANUALLY_CONFIRMED,
                FILTER_HOME
            );
            break;

        case 2:
            bottles_returned = true;
            record_event(
                TXT_BOTTLES_RETURNED,
                TXT_CRATE_EMPTIED,
                FILTER_HOME
            );
            break;

        case 3:
            milo_fed = !milo_fed;
            record_event(
                milo_fed
                    ? TXT_BREAKFAST_MILO
                    : TXT_MILO_FEEDING_RESET,
                TXT_FOOD_BOWL_UPDATE,
                FILTER_MILO
            );
            break;

        case 4:
            milo_walked = !milo_walked;
            record_event(
                milo_walked
                    ? TXT_MORNING_WALK
                    : TXT_MILO_WALK_RESET,
                TXT_WALK_UPDATED,
                FILTER_MILO
            );
            break;

        case 5:
            gft_outside = !gft_outside;
            record_event(
                gft_outside
                    ? TXT_GFT_OUTSIDE
                    : TXT_GFT_RETURNED,
                TXT_CONTAINER_POSITION_CHANGED,
                FILTER_HOME
            );
            break;

        case 6:
            setLanguage(
                isDutch()
                    ? LANGUAGE_ENGLISH
                    : LANGUAGE_DUTCH
            );
            saveLanguage(isDutch() ? 1 : 0);
            break;

        case 7:
            setDarkMode(!isDarkMode());
            saveDarkMode(isDarkMode());
            break;

        case 8:
            notifications = !notifications;
            break;

        case 9: {
            uint8_t next_size = (getTextSize() + 1) % 3;
            setTextSize(next_size);
            saveTextSize(next_size);
            break;
        }

        case 10:
            member_count++;
            if (member_count > 5) member_count = 1;
            break;

        case 11:
            station_enabled[ST_MILO] = !station_enabled[ST_MILO];
            saveStationEnabled(ST_MILO, station_enabled[ST_MILO]);
            break;

        case 12:
            station_enabled[ST_MAIL] = !station_enabled[ST_MAIL];
            saveStationEnabled(ST_MAIL, station_enabled[ST_MAIL]);
            break;

        case 13:
            station_enabled[ST_BOTTLES] = !station_enabled[ST_BOTTLES];
            saveStationEnabled(ST_BOTTLES, station_enabled[ST_BOTTLES]);
            break;

        case 14:
            station_enabled[ST_TRASH] = !station_enabled[ST_TRASH];
            saveStationEnabled(ST_TRASH, station_enabled[ST_TRASH]);
            break;

        case 15:
            gft_shown = !gft_shown;
            break;

        case 16:
            pmd_shown = !pmd_shown;
            break;

        case 17:
            rest_shown = !rest_shown;
            break;

        case 18:
            paper_shown = !paper_shown;
            break;

        case 19:
            activity_filter = FILTER_ALL;
            page = PAGE_ACTIVITY;
            break;

        case 20:
            activity_filter = FILTER_HOME;
            page = PAGE_ACTIVITY;
            break;

        case 21:
            activity_filter = FILTER_MILO;
            page = PAGE_ACTIVITY;
            break;

        case 22:
            mail_collected = false;
            break;

        case 23:
            bottles_returned = false;
            break;

        case 24:
            page = PAGE_HOME;
            break;

        case 25:
            page = PAGE_WIFI;
            break;

        case 26:
            page = PAGE_SETTINGS;
            break;

        case 27:
            page = PAGE_DOCKING_STATIONS;
            break;
    }

    render();
}

// --------------------------------------------------
// Home page
// --------------------------------------------------

static void add_battery_indicator(
    lv_obj_t *card,
    int battery,
    int x
) {
    lv_color_t battery_color;

    if (battery > 50)
        battery_color = C_SAGE_INK;
    else if (battery >= 20)
        battery_color = C_AMBER_INK;
    else
        battery_color = C_RED_INK;

    char text[16];
    snprintf(text, sizeof(text), "%d%%", battery);

    label(card, text, x, 5, battery_color, true);
}

static void render_home(lv_obj_t *root) {
    header(root, getText(TXT_LITTLE_CLOSER));

    label(
        root,
        getText(TXT_HOME_IN_LOOP),
        40, 82, C_TEXT, true
    );

    label(
        root,
        getText(TXT_HOME_UPDATES),
        40, 107, C_MUTED
    );

    int attention =
        (!mail_collected && station_enabled[ST_MAIL]) +
        (!bottles_returned && station_enabled[ST_BOTTLES]);

    const char *summary = attention
        ? getText(TXT_NEED_ATTENTION)
        : getText(TXT_ALL_TAKEN_CARE);

    struct CardPosition {
        int x;
        int y;
        int width;
        int battery_x;
    };

    int card_index = 0;

    auto next_card_position = [&]() -> CardPosition {
        int column = card_index % 2;
        int row = card_index / 2;
        card_index++;

        return {
            column == 0 ? 24 : 402,
            192 + row * 143,
            column == 0 ? 362 : 374,
            column == 0 ? 310 : 322
        };
    };

    lv_obj_t *banner = lv_obj_create(root);

    lv_obj_set_pos(banner, 24, 132);
    lv_obj_set_size(banner, 752, 48);

    lv_obj_remove_flag(banner, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_set_style_bg_color(banner, C_ROSE, 0);
    lv_obj_set_style_bg_opa(banner, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(banner, 13, 0);
    lv_obj_set_style_border_width(banner, 0, 0);

    label(banner, summary, 14, -4, C_ROSE_INK, true);

    if (station_enabled[ST_MILO]) {
        const CardPosition pos = next_card_position();

        lv_obj_t *milo_card = make_card(
            root,
            pos.x, pos.y, pos.width, 130,
            getText(TXT_MILOS_DAY),
            getText(TXT_HAPPY_DOG),
            milo_fed && milo_walked
                ? getText(TXT_FED_WALKED)
                : getText(TXT_NEEDS_CARE),
            getText(TXT_MILO_STATIONS),
            milo_fed && milo_walked ? C_SAGE_INK : C_AMBER_INK,
            milo_fed && milo_walked ? C_SAGE : C_AMBER,
            100 + ST_MILO
        );

        add_battery_indicator(
            milo_card,
            station_battery[ST_MILO],
            pos.battery_x
        );
    }

    if (station_enabled[ST_MAIL]) {
        const CardPosition pos = next_card_position();

        lv_obj_t *mail_card = make_card(
            root,
            pos.x, pos.y, pos.width, 130,
            getText(TXT_MAILBOX),
            getText(TXT_SOMETHING_FOR_YOU),
            mail_collected
                ? getText(TXT_ALL_COLLECTED)
                : getText(TXT_YOU_GOT_MAIL),
            mail_collected
                ? getText(TXT_NOTHING_WAITING)
                : getText(TXT_MAIL_ARRIVED),
            mail_collected ? C_SAGE_INK : C_AMBER_INK,
            mail_collected ? C_SAGE : C_AMBER,
            100 + ST_MAIL
        );

        add_battery_indicator(
            mail_card,
            station_battery[ST_MAIL],
            pos.battery_x
        );
    }

    if (station_enabled[ST_BOTTLES]) {
        const CardPosition pos = next_card_position();

        lv_obj_t *bottles_card = make_card(
            root,
            pos.x, pos.y, pos.width, 130,
            getText(TXT_BOTTLE_CRATE),
            getText(TXT_RETURNS_ADD_UP),
            bottles_returned
                ? getText(TXT_PLENTY_SPACE)
                : getText(TXT_ALMOST_FULL),
            bottles_returned
                ? getText(TXT_CRATE_EMPTY)
                : getText(TXT_RETURN_TRIP),
            bottles_returned ? C_SAGE_INK : C_AMBER_INK,
            bottles_returned ? C_SAGE : C_AMBER,
            100 + ST_BOTTLES
        );

        add_battery_indicator(
            bottles_card,
            station_battery[ST_BOTTLES],
            pos.battery_x
        );
    }

    if (station_enabled[ST_TRASH]) {
        lv_color_t trash_bg;
        lv_color_t trash_ink;

        const char *trash_status;
        const char *trash_detail;

        if (days_until_collection < 0) {
            trash_bg = C_RED;
            trash_ink = C_RED_INK;
            trash_status = getText(TXT_COLLECTION_OVERDUE);
            trash_detail = getText(TXT_BIN_NEEDS_COLLECTING);
        }
        else if (days_until_collection <= 2) {
            trash_bg = C_AMBER;
            trash_ink = C_AMBER_INK;
            trash_status = getText(TXT_COLLECTION_APPROACHING);
            trash_detail = getText(TXT_PREPARE_BIN);
        }
        else {
            trash_bg = C_SAGE;
            trash_ink = C_SAGE_INK;
            trash_status = getText(TXT_ALL_LOOKING_GOOD);
            trash_detail = getText(TXT_NEXT_COLLECTION);
        }

        const CardPosition pos = next_card_position();

        lv_obj_t *trash_card = make_card(
            root,
            pos.x, pos.y, pos.width, 130,
            getText(TXT_TRASH_CONTAINERS),
            getText(TXT_FRESH_START_OUTSIDE),
            trash_status,
            trash_detail,
            trash_ink,
            trash_bg,
            100 + ST_TRASH
        );

        add_battery_indicator(
            trash_card,
            station_battery[ST_TRASH],
            pos.battery_x
        );
    }
}

// --------------------------------------------------
// Detail page
// --------------------------------------------------

static void render_detail(lv_obj_t *root) {
    const char *title = "";
    const char *subtitle = "";
    const char *status = "";
    const char *reading = "";
    const char *desc = "";

    lv_color_t accent = C_SAGE_INK;

    if (detail == ST_MILO) {
        title = getText(TXT_MILOS_DAY);
        subtitle = getText(TXT_HAPPY_DOG);

        status = (milo_fed && milo_walked)
            ? getText(TXT_ALL_TAKEN_CARE)
            : getText(TXT_NEEDS_CARE);

        reading = getText(TXT_MILO_TIMES);
        desc = getText(TXT_MILO_DESCRIPTION);

        accent = C_AMBER_INK;
    }

    if (detail == ST_MAIL) {
        title = getText(TXT_MAILBOX);
        subtitle = getText(TXT_SOMETHING_FOR_YOU);

        status = mail_collected
            ? getText(TXT_MAILBOX_EMPTY)
            : getText(TXT_READY_TO_COLLECT);

        reading = mail_collected
            ? getText(TXT_NOTHING_WAITING)
            : getText(TXT_MAIL_ARRIVED);

        desc = getText(TXT_MAIL_DESCRIPTION);

        accent = C_LILAC_INK;
    }

    if (detail == ST_BOTTLES) {
        title = getText(TXT_BOTTLE_CRATE);
        subtitle = getText(TXT_RETURNS_ADD_UP);

        status = bottles_returned
            ? getText(TXT_PLENTY_SPACE)
            : getText(TXT_ALMOST_FULL);

        reading = bottles_returned
            ? getText(TXT_CRATE_EMPTY)
            : getText(TXT_RETURN_TRIP);

        desc = getText(TXT_BOTTLE_DESCRIPTION);

        accent = C_SAGE_INK;
    }

    if (detail == ST_TRASH) {
        title = getText(TXT_TRASH_CONTAINERS);
        subtitle = getText(TXT_FRESH_START_OUTSIDE);
        status = getText(TXT_EMPTIED_YESTERDAY);
        reading = getText(TXT_NEXT_COLLECTION);
        desc = getText(TXT_TRASH_DESCRIPTION);

        accent = C_AMBER_INK;
    }

    header(root, title);

    make_button(
        root,
        getText(TXT_BACK_OVERVIEW),
        24, 78, 190, 36,
        C_ROSE, C_ROSE_INK,
        24
    );

    lv_obj_t *panel = lv_obj_create(root);

    lv_obj_set_pos(panel, 24, 128);
    lv_obj_set_size(panel, 752, 174);

    lv_obj_set_style_bg_color(panel, C_PANEL, 0);
    lv_obj_set_style_bg_opa(panel, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(panel, C_LINE, 0);
    lv_obj_set_style_border_width(panel, 1, 0);
    lv_obj_set_style_radius(panel, 18, 0);

    lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE);

    label(panel, title, 18, 15, C_TEXT, true);
    label(panel, subtitle, 18, 42, C_MUTED);
    label(panel, status, 18, 76, accent, true);
    label(panel, reading, 18, 103, C_TEXT);
    label(panel, desc, 18, 132, C_MUTED);

    if (detail == ST_MILO) {
        make_button(
            root,
            milo_fed
                ? getText(TXT_UNDO_FEEDING)
                : getText(TXT_FED_MILO),
            24, 322, 170, 42,
            C_AMBER, C_AMBER_INK, 3
        );

        make_button(
            root,
            milo_walked
                ? getText(TXT_UNDO_WALK)
                : getText(TXT_WALKED_MILO),
            205, 322, 170, 42,
            C_AMBER, C_AMBER_INK, 4
        );
    }

    if (detail == ST_MAIL) {
        make_button(
            root,
            mail_collected
                ? getText(TXT_RESET_DEMO)
                : getText(TXT_MARK_MAIL_COLLECTED),
            24, 322, 250, 42,
            C_LILAC, C_LILAC_INK,
            mail_collected ? 22 : 1
        );
    }

    if (detail == ST_BOTTLES) {
        make_button(
            root,
            bottles_returned
                ? getText(TXT_RESET_DEMO)
                : getText(TXT_MARK_BOTTLES_RETURNED),
            24, 322, 270, 42,
            C_SAGE, C_SAGE_INK,
            bottles_returned ? 23 : 2
        );
    }

    if (detail == ST_TRASH) {
        label(
            root,
            getText(TXT_BIN_TYPES),
            24, 316, C_TEXT, true
        );

        char a[24], b[24], c[32], d[24];

        snprintf(
            a, sizeof(a),
            "%s%s",
            gft_shown ? "ON " : "OFF ",
            "GFT"
        );

        snprintf(
            b, sizeof(b),
            "%sPMD",
            pmd_shown ? "ON " : "OFF "
        );

        snprintf(
            c, sizeof(c),
            "%s%s",
            rest_shown ? "ON " : "OFF ",
            getText(TXT_GENERAL_WASTE)
        );

        snprintf(
            d, sizeof(d),
            "%s%s",
            paper_shown ? "ON " : "OFF ",
            getText(TXT_PAPER)
        );

        make_button(
            root, a, 24, 344, 105, 38,
            gft_shown ? C_SAGE : C_BG,
            C_SAGE_INK, 15
        );

        make_button(
            root, b, 138, 344, 105, 38,
            pmd_shown ? C_SAGE : C_BG,
            C_SAGE_INK, 16
        );

        make_button(
            root, c, 252, 344, 145, 38,
            rest_shown ? C_SAGE : C_BG,
            C_SAGE_INK, 17
        );

        make_button(
            root, d, 406, 344, 105, 38,
            paper_shown ? C_SAGE : C_BG,
            C_SAGE_INK, 18
        );

        make_button(
            root,
            gft_outside
                ? getText(TXT_AT_CURB)
                : getText(TXT_STILL_IN_SPOT),
            24, 391, 190, 36,
            C_AMBER, C_AMBER_INK, 5
        );
    }

    label(
        root,
        getText(TXT_SIMULATED_STATION),
        24, 447, C_MUTED
    );
}

// --------------------------------------------------
// Activity page
// --------------------------------------------------

static void render_activity(lv_obj_t *root) {
    header(root, getText(TXT_LITTLE_MOMENTS));

    label(
        root,
        getText(TXT_ACTIVITY_JOURNAL),
        24, 80, C_TEXT, true
    );

    label(
        root,
        getText(TXT_ACTIVITY_DESCRIPTION),
        24, 103, C_MUTED
    );

    lv_obj_t *today_card = lv_obj_create(root);

    lv_obj_set_pos(today_card, 24, 132);
    lv_obj_set_size(today_card, 362, 52);

    lv_obj_remove_flag(today_card, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_set_style_bg_color(today_card, C_ROSE, 0);
    lv_obj_set_style_bg_opa(today_card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(today_card, 0, 0);
    lv_obj_set_style_radius(today_card, 12, 0);

    char count_text[32];

    snprintf(
        count_text,
        sizeof(count_text),
        "%d entries",
        activity_count
    );

    label(
        today_card,
        getText(TXT_TODAYS_ACTIVITY),
        12, -10, C_ROSE_INK, true
    );

    label(
        today_card,
        count_text,
        12, 10, C_ROSE_INK, true
    );

    lv_obj_t *latest_card = lv_obj_create(root);

    lv_obj_set_pos(latest_card, 402, 132);
    lv_obj_set_size(latest_card, 374, 52);

    lv_obj_remove_flag(latest_card, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_set_style_bg_color(latest_card, C_PANEL, 0);
    lv_obj_set_style_bg_opa(latest_card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(latest_card, C_LINE, 0);
    lv_obj_set_style_border_width(latest_card, 1, 0);
    lv_obj_set_style_radius(latest_card, 12, 0);

    label(
        latest_card,
        getText(TXT_LATEST_UPDATE),
        12, -10, C_MUTED, true
    );

    if (activity_count > 0) {
        label(
            latest_card,
            activities[0].time,
            12, 10, C_TEXT, true
        );
    }

    make_button(
        root,
        getText(TXT_ALL),
        24, 195, 92, 32,
        activity_filter == FILTER_ALL ? C_ROSE : C_PANEL,
        C_ROSE_INK, 19
    );

    make_button(
        root,
        getText(TXT_HOME),
        124, 195, 92, 32,
        activity_filter == FILTER_HOME ? C_ROSE : C_PANEL,
        C_ROSE_INK, 20
    );

    make_button(
        root,
        "Milo",
        224, 195, 92, 32,
        activity_filter == FILTER_MILO ? C_ROSE : C_PANEL,
        C_ROSE_INK, 21
    );

    label(
        root,
        getText(TXT_RECENT_ENTRIES),
        24, 235, C_MUTED, true
    );

    lv_obj_t *activity_list = lv_obj_create(root);

    lv_obj_set_pos(activity_list, 24, 255);
    lv_obj_set_size(activity_list, 752, 180);

    lv_obj_set_style_bg_opa(activity_list, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(activity_list, 0, 0);
    lv_obj_set_style_pad_all(activity_list, 0, 0);

    lv_obj_add_flag(activity_list, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(activity_list, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(activity_list, LV_SCROLLBAR_MODE_AUTO);

    int visible_count = 0;

    for (int i = 0; i < activity_count; i++) {
        if (
            activity_filter != FILTER_ALL &&
            activity_filter != activities[i].category
        ) {
            continue;
        }

        lv_obj_t *r = lv_obj_create(activity_list);

        lv_obj_set_pos(r, 0, visible_count * 64);
        lv_obj_set_size(r, 752, 60);

        lv_obj_remove_flag(r, LV_OBJ_FLAG_SCROLLABLE);

        lv_obj_set_style_bg_color(r, C_PANEL, 0);
        lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(r, C_LINE, 0);
        lv_obj_set_style_border_width(r, 1, 0);
        lv_obj_set_style_radius(r, 10, 0);

        label(r, activities[i].time, 12, -5, C_ROSE_INK, true);
        label(r, activities[i].date, 12, 14, C_MUTED);

        label(r, activities[i].event, 125, -6, C_TEXT, true);
        label(r, activities[i].detail, 125, 13, C_MUTED);

        visible_count++;
    }

    if (visible_count == 0) {
        label(
            root,
            getText(TXT_NO_ACTIVITY),
            24, 270, C_MUTED
        );
    }

    label(
        root,
        getText(TXT_DEMO_ACTIVITY),
        24, 454, C_MUTED
    );
}

// --------------------------------------------------
// Settings helpers and pages
// --------------------------------------------------

static void setting_row(
    lv_obj_t *root,
    int y,
    const char *name,
    const char *value,
    int id,
    lv_color_t tint = C_ROSE
) {
    lv_obj_t *r = lv_obj_create(root);

    lv_obj_set_pos(r, 24, y);
    lv_obj_set_size(r, 752, 58);

    lv_obj_set_style_bg_color(r, C_PANEL, 0);
    lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(r, C_LINE, 0);
    lv_obj_set_style_border_width(r, 1, 0);
    lv_obj_set_style_radius(r, 10, 0);

    lv_obj_remove_flag(r, LV_OBJ_FLAG_SCROLLABLE);

    label(r, name, 12, 1, C_TEXT, true);

    make_button(
        r, value,
        535, -10, 180, 32,
        tint, C_ROSE_INK, id
    );
}

static void setting_navigation_row(
    lv_obj_t *root,
    int y,
    const char *name,
    const char *description,
    int id
) {
    lv_obj_t *r = lv_obj_create(root);

    lv_obj_set_pos(r, 24, y);
    lv_obj_set_size(r, 752, 58);

    lv_obj_remove_flag(r, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_set_style_bg_color(r, C_PANEL, 0);
    lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(r, C_LINE, 0);
    lv_obj_set_style_border_width(r, 1, 0);
    lv_obj_set_style_radius(r, 10, 0);
    lv_obj_set_style_pad_all(r, 0, 0);

    label(r, name, 12, 1, C_TEXT, true);
    label(r, description, 12, 23, C_MUTED);
    label(r, ">", 715, 13, C_ROSE_INK, true);

    lv_obj_add_flag(r, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_add_event_cb(
        r,
        action_event,
        LV_EVENT_CLICKED,
        (void *)(intptr_t)id
    );
}

static void placeholder_event(lv_event_t *e);

static void pair_station_event(lv_event_t *e) {
    (void)e;
    startDiscovery();
}

static void render_wifi(lv_obj_t *root) {
    header(root, getText(TXT_WIFI_CONNECTION));

    make_button(
        root,
        getText(TXT_BACK_SETTINGS),
        24, 78, 205, 40,
        C_ROSE, C_ROSE_INK, 26
    );

    lv_obj_t *status_card = lv_obj_create(root);

    lv_obj_set_pos(status_card, 24, 130);
    lv_obj_set_size(status_card, 752, 62);

    lv_obj_remove_flag(status_card, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_set_style_bg_color(status_card, C_PANEL, 0);
    lv_obj_set_style_bg_opa(status_card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(status_card, C_LINE, 0);
    lv_obj_set_style_border_width(status_card, 1, 0);
    lv_obj_set_style_radius(status_card, 12, 0);

    label(
        status_card,
        getText(TXT_WIFI_INACTIVE),
        14, 7, C_AMBER_INK, true
    );

    label(
        status_card,
        getText(TXT_NETWORK_HANDLED_SEPARATELY),
        14, 32, C_MUTED
    );

    label(
        root,
        getText(TXT_AVAILABLE_NETWORKS),
        24, 210, C_TEXT, true
    );

    make_button(
        root,
        getText(TXT_SCAN_AGAIN),
        625, 199, 151, 38,
        C_ROSE, C_ROSE_INK, 0,
        placeholder_event
    );

    label(
        root,
        getText(TXT_SCANNING_DISABLED),
        25, 260, C_MUTED
    );
}

static void render_settings(lv_obj_t *root) {
    header(root, getText(TXT_MAKE_YOURSELF_HOME));

    lv_obj_t *content = lv_obj_create(root);

    lv_obj_set_pos(content, 0, 66);
    lv_obj_set_size(content, 800, 414);

    lv_obj_set_style_bg_opa(content, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(content, 0, 0);
    lv_obj_set_style_pad_all(content, 0, 0);

    lv_obj_add_flag(content, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(content, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(content, LV_SCROLLBAR_MODE_AUTO);

    label(
        content,
        getText(TXT_SETTINGS),
        24, 8, C_TEXT, true
    );

    setting_row(
        content, 45,
        getText(TXT_LANGUAGE),
        isDutch() ? "Nederlands" : "English",
        6
    );

    setting_row(
        content, 120,
        getText(TXT_APPEARANCE),
        isDarkMode()
            ? getText(TXT_DARK_MODE)
            : getText(TXT_LIGHT_MODE),
        7
    );

    uint8_t current_size = getTextSize();

    const char *size_label =
        current_size == TEXT_SIZE_STANDARD
            ? getText(TXT_STANDARD)
            : current_size == TEXT_SIZE_LARGE
                ? getText(TXT_LARGE)
                : getText(TXT_EXTRA_LARGE);

    setting_row(
        content, 195,
        getText(TXT_TEXT_SIZE),
        size_label,
        9
    );

    setting_row(
        content, 270,
        getText(TXT_IN_APP_ALERTS),
        notifications
            ? getText(TXT_ENABLED)
            : getText(TXT_PAUSED),
        8
    );

    setting_row(
        content, 345,
        getText(TXT_HOUSEHOLD_MEMBERS),
        member_count == 1 ? "1 member" :
        member_count == 2 ? "2 members" :
        member_count == 3 ? "3 members" :
        member_count == 4 ? "4 members" : "5 members",
        10
    );

    setting_navigation_row(
        content,
        420,
        getText(TXT_WIFI_CONNECTION),
        getText(TXT_SETUP_INACTIVE),
        25
    );

    setting_navigation_row(
        content,
        495,
        getText(TXT_ADD_STATIONS),
        getText(TXT_CONNECT_STATIONS),
        27
    );

    label(
        content,
        getText(TXT_CONNECTED_STATIONS),
        24, 570, C_TEXT, true
    );

    char station_labels[4][32];

    snprintf(
        station_labels[0],
        sizeof(station_labels[0]),
        "Milo %s",
        station_enabled[0] ? "ON" : "OFF"
    );

    snprintf(
        station_labels[1],
        sizeof(station_labels[1]),
        "%s %s",
        getText(TXT_MAILBOX),
        station_enabled[1] ? "ON" : "OFF"
    );

    snprintf(
        station_labels[2],
        sizeof(station_labels[2]),
        "%s %s",
        getText(TXT_BOTTLES),
        station_enabled[2] ? "ON" : "OFF"
    );

    snprintf(
        station_labels[3],
        sizeof(station_labels[3]),
        "%s %s",
        getText(TXT_TRASH),
        station_enabled[3] ? "ON" : "OFF"
    );

    make_button(
        content, station_labels[0],
        24, 600, 170, 38,
        station_enabled[0] ? C_SAGE : C_BG,
        C_SAGE_INK, 11
    );

    make_button(
        content, station_labels[1],
        204, 600, 170, 38,
        station_enabled[1] ? C_SAGE : C_BG,
        C_SAGE_INK, 12
    );

    make_button(
        content, station_labels[2],
        384, 600, 170, 38,
        station_enabled[2] ? C_SAGE : C_BG,
        C_SAGE_INK, 13
    );

    make_button(
        content, station_labels[3],
        564, 600, 170, 38,
        station_enabled[3] ? C_SAGE : C_BG,
        C_SAGE_INK, 14
    );

    label(
        content,
        getText(TXT_DEMO_PROTOTYPE),
        24, 655, C_MUTED
    );
}

static void placeholder_event(lv_event_t *e) {
    (void)e;
}

static void docking_wifi_toggle_event(lv_event_t *e) {
    (void)e;
    render();
}

static void disconnect_station_event(lv_event_t *e) {
    (void)e;
    disconnectStations();
}

// --------------------------------------------------
// Docking station page
// --------------------------------------------------

static void render_saved_macs(lv_obj_t *root) {
    // Create a scrollable area for the saved addresses.
    lv_obj_t *list = lv_obj_create(root);

    lv_obj_set_pos(list, 24, 105);
    lv_obj_set_size(list, 752, 245);

    lv_obj_set_style_bg_color(list, C_PANEL, 0);
    lv_obj_set_style_bg_opa(list, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(list, 0, 0);
    lv_obj_set_style_radius(list, 8, 0);

    lv_obj_set_scroll_dir(list, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_AUTO);

    uint8_t count = loadStationMacCount();

    String addresses;

    if (count == 0) {
        addresses = "No saved docking stations.";
    } else {
        for (uint8_t i = 0; i < count; i++) {
            uint8_t mac[6];

            if (!loadStationMac(i, mac)) {
                continue;
            }

            char mac_string[32];

            snprintf(
                mac_string,
                sizeof(mac_string),
                "%02X:%02X:%02X:%02X:%02X:%02X",
                mac[0], mac[1], mac[2],
                mac[3], mac[4], mac[5]
            );

            addresses += mac_string;
            addresses += "\n";
        }
    }

    label(
        list,
        addresses.c_str(),
        12, 12,
        C_TEXT
    );
}

static void render_docking_stations(lv_obj_t *root) {
    header(root, getText(TXT_ADD_STATIONS));

    label(
        root,
        getText(TXT_CONNECT_STATIONS_DOT),
        24, 105, C_TEXT, true
    );

    // label(
    //     root,
    //     getText(TXT_ESPNOW_INACTIVE),
    //     24, 165, C_MUTED
    // );

    // label(
    //     root,
    //     getText(TXT_PAIRING_FUTURE),
    //     24, 195, C_MUTED
    // );

    render_saved_macs(root);

    make_button(
        root,
        getText(TXT_PAIR_STATION),
        24, 370, 230, 48,
        C_ROSE, C_ROSE_INK, 0,
        pair_station_event
    );

    make_button(
        root,
        getText(TXT_CONTINUE),
        285, 370, 230, 48,
        C_ROSE, C_ROSE_INK, 0,
        disconnect_station_event
    );

    make_button(
        root,
        getText(TXT_STOP_SWEEP),
        546, 370, 230, 48,
        C_ROSE, C_ROSE_INK, 0,
        placeholder_event
    );

    make_button(
        root,
        getText(TXT_START_SWEEP),
        24, 430, 280, 38,
        C_ROSE, C_ROSE_INK, 0,
        placeholder_event
    );
}

// --------------------------------------------------
// Main rendering
// --------------------------------------------------

static void render() {
    updateAppearanceColors();

    lv_obj_t *root = lv_screen_active();
    lv_obj_clean(root);

    lv_obj_set_style_bg_color(root, C_BG, 0);
    lv_obj_set_style_bg_opa(root, LV_OPA_COVER, 0);

    if (page == PAGE_HOME)
        render_home(root);
    else if (page == PAGE_ACTIVITY)
        render_activity(root);
    else if (page == PAGE_SETTINGS)
        render_settings(root);
    else if (page == PAGE_WIFI)
        render_wifi(root);
    else if (page == PAGE_DOCKING_STATIONS)
        render_docking_stations(root);
    else
        render_detail(root);
}

// --------------------------------------------------
// Public display functions
// --------------------------------------------------

void display_init() {
    for (int i = 0; i < 4; i++) {
        station_enabled[i] = loadStationEnabled(i);
    }

    setLanguage(loadLanguage());
    setDarkMode(loadDarkMode());
    setTextSize(loadTextSize());

    display_ready = setup_display_hardware();

    if (!display_ready) {
        return;
    }

    init_demo_activity();
    render();
}

void display_loop() {
    if (!display_ready) {
        return;
    }

    espnowLoop();

    lv_task_handler();
    delay(5);
}

