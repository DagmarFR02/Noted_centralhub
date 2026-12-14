// #include "display.h"
// #include "communication/wifi.h"
// // #include "communication/espnow.h"
// // #include <esp_now.h>

// #include <Arduino.h>
// #include <WiFi.h>
#include <lvgl.h>
#include <Arduino_GFX_Library.h>
#include "TAMC_GT911.h"

#include "display.h"

#include <Arduino.h>

// Jingcai ESP32-8048S070C display and touch configuration.
#define TFT_BL 2
#define TOUCH_GT911_SCL 20
#define TOUCH_GT911_SDA 19
#define TOUCH_GT911_INT -1
#define TOUCH_GT911_RST 38
#define TOUCH_MAP_X1 800
#define TOUCH_MAP_X2 0
#define TOUCH_MAP_Y1 480
#define TOUCH_MAP_Y2 0
#define GFX_BL 2

// typedef struct __attribute__((packed)) {
//     uint8_t type;
//     uint8_t preferredChannel;
// } channel_message_t;

// static const uint8_t MSG_CHANNEL_PREFERENCE = 1;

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

static void my_disp_flush(lv_display_t *display, const lv_area_t *area, uint8_t *px_map) {
#ifndef DIRECT_MODE
    uint32_t w = lv_area_get_width(area);
    uint32_t h = lv_area_get_height(area);
    gfx.draw16bitRGBBitmap(area->x1, area->y1, (uint16_t *)px_map, w, h);
#endif
    lv_disp_flush_ready(display);
}

static void my_touchpad_read(lv_indev_t *indev, lv_indev_data_t *data) {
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

// static void continue_sweep_event(lv_event_t *e) {
//     (void)e;

//     continueChannelSweep();
// }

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
    lv_display_set_buffers(disp, disp_draw_buf, NULL, bufSize * 2,
                           LV_DISPLAY_RENDER_MODE_PARTIAL);

    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, my_touchpad_read);

    Serial.println("Display setup complete.");
    return true;
}

#include <stdio.h>
#include <string.h>

enum Page { PAGE_HOME, PAGE_ACTIVITY, PAGE_SETTINGS, PAGE_DETAIL, PAGE_WIFI, PAGE_DOCKING_STATIONS };
enum Station { ST_MILO, ST_MAIL, ST_BOTTLES, ST_TRASH };
enum ActivityFilter { FILTER_ALL, FILTER_HOME, FILTER_MILO };

static Page page = PAGE_HOME;
static Station detail = ST_MILO;
static ActivityFilter activity_filter = FILTER_ALL;
static bool dutch = false;
static bool dark_mode = false;
static bool notifications = true;
static bool mail_collected = false;
static bool bottles_returned = false;
static bool milo_fed = true;
static bool milo_walked = true;
static bool gft_shown = true, pmd_shown = true, rest_shown = true, paper_shown = false;
static bool gft_outside = false;
static bool station_enabled[4] = {true, true, true, true};
static int member_count = 1;
static int text_scale = 0;
static int activity_count = 0;
static char latest_event[96] = "Mail has arrived";
static char latest_detail[96] = "Mailbox opened - Front garden";
static char latest_time[24] = "10:42 AM";
static int days_until_collection = 6;
static int station_battery[4] = {
  92, 48, 76, 35
};

static lv_color_t C_BG, C_PANEL, C_TEXT, C_MUTED, C_LINE;
static const lv_color_t C_ROSE = lv_color_hex(0x7D5267);
static const lv_color_t C_SAGE = lv_color_hex(0x3F6247);
static const lv_color_t C_LILAC = lv_color_hex(0x7D5267);
static const lv_color_t C_AMBER = lv_color_hex(0x9E6720);
static const lv_color_t C_RED = lv_color_hex(0xB84A39);

static lv_color_t C_ROSE_INK;
static lv_color_t C_SAGE_INK;
static lv_color_t C_LILAC_INK;
static lv_color_t C_AMBER_INK;
static lv_color_t C_RED_INK;

static const char *tr(const char *en, const char *nl) { return dutch ? nl : en; }
static void render();
static void render_wifi(lv_obj_t *root);
// static char wifi_selected_ssid[33] = {0};
// static bool wifi_password_entry = false;
// static bool wifi_ui_connecting = false;
// static unsigned long wifi_connect_started_at = 0;
// static char wifi_ui_message[100] = "";
// static WiFiScanState last_wifi_scan_state = HUB_WIFI_SCAN_IDLE;
// static wl_status_t last_wifi_status = WL_IDLE_STATUS;

// static void wifi_scan_event(lv_event_t *e);
// static void wifi_network_event(lv_event_t *e);
// static void wifi_keyboard_event(lv_event_t *e);
// static void wifi_cancel_password_event(lv_event_t *e);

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
  if(last >= MAX_ACTIVITIES) {
    last = MAX_ACTIVITIES - 1;
  } else {
    activity_count++;
  }

  for(int i = last; i > 0; i--) {
    activities[i] = activities[i - 1];
  }

  snprintf(activities[0].time, sizeof(activities[0].time), "%s", time);
  snprintf(activities[0].event, sizeof(activities[0].event), "%s", event);
  snprintf(activities[0].detail, sizeof(activities[0].detail), "%s", detail);
  snprintf(activities[0].date, sizeof(activities[0].date), "%s", date);

  activities[0].category = category;
}

static void record_event(const char *en, const char *nl,
                         const char *detail_en, const char *detail_nl) {
  const char *event = tr(en, nl);
  const char *detail = tr(detail_en, detail_nl);
  const char *time = tr("Just now", "Zojuist");

  snprintf(latest_event, sizeof(latest_event), "%s", event);
  snprintf(latest_detail, sizeof(latest_detail), "%s", detail);
  snprintf(latest_time, sizeof(latest_time), "%s", time);

  int category = FILTER_HOME;

  if (strstr(en, "Milo") != nullptr ||
      strstr(en, "walk") != nullptr ||
      strstr(en, "Breakfast") != nullptr) {
    category = FILTER_MILO;
  }

  add_activity(time, event, detail, "TODAY", category);
}

static void init_demo_activity() {
  if(activity_count > 0) return;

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

static void colors() {
  if(dark_mode) {
    C_BG    = lv_color_hex(0x1E2220);
    C_PANEL = lv_color_hex(0x292F2B);
    C_TEXT  = lv_color_hex(0xFAF8F5);
    C_MUTED = lv_color_hex(0xC2C5BF);
    C_LINE  = lv_color_hex(0x414943);
  } else {
    C_BG    = lv_color_hex(0xFAF8F5);
    C_PANEL = lv_color_hex(0xFFFFFF);
    C_TEXT  = lv_color_hex(0x1E2220);
    C_MUTED = lv_color_hex(0xAAA59E);
    C_LINE  = lv_color_hex(0xDED9D2);
  }
  if(dark_mode) {
    C_ROSE_INK  = lv_color_hex(0xFAF8F5);
    C_SAGE_INK  = lv_color_hex(0xFAF8F5);
    C_LILAC_INK = lv_color_hex(0xFAF8F5);
    C_AMBER_INK = lv_color_hex(0xFAF8F5);
    C_RED_INK   = lv_color_hex(0xFAF8F5);
  } else {
    C_ROSE_INK  = lv_color_hex(0x1E2220);
    C_SAGE_INK  = lv_color_hex(0x1E2220);
    C_LILAC_INK = lv_color_hex(0x1E2220);
    C_AMBER_INK = lv_color_hex(0x1E2220);
    C_RED_INK   = lv_color_hex(0x1E2220);
  }
}
static void label(lv_obj_t *p, const char *txt, int x, int y, lv_color_t color, bool bold=false) {
  lv_obj_t *o = lv_label_create(p); lv_label_set_text(o, txt); lv_obj_set_pos(o, x, y);
  lv_obj_set_style_text_font(o, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(o, color, 0);
  if (bold) lv_obj_set_style_text_font(o, &lv_font_montserrat_14, 0);
  lv_label_set_long_mode(o, LV_LABEL_LONG_DOT);
}
static void button_style(lv_obj_t *b, lv_color_t bg, lv_color_t fg) {
  lv_obj_set_style_bg_color(b, bg, 0); lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(b, 12, 0); lv_obj_set_style_border_width(b, 0, 0);
  lv_obj_set_style_text_color(b, fg, 0); lv_obj_set_style_pad_hor(b, 5, 0);
  lv_obj_set_style_pad_ver(b, 3, 0);
}
static void nav_event(lv_event_t *e);
static void action_event(lv_event_t *e);
static lv_obj_t *make_button(lv_obj_t *p, const char *txt, int x, int y, int w, int h,
                             lv_color_t bg, lv_color_t fg, intptr_t id, lv_event_cb_t cb=action_event) {
  lv_obj_t *b = lv_button_create(p); lv_obj_set_pos(b, x, y); lv_obj_set_size(b, w, h);
  button_style(b, bg, fg); lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, (void*)id);
  lv_obj_t *t = lv_label_create(b); lv_label_set_text(t, txt); lv_obj_center(t); return b;
}

static lv_obj_t *make_card(lv_obj_t *p, int x, int y, int w, int h, const char *eyebrow,
                           const char *title, const char *status, const char *sub,
                           lv_color_t accent, lv_color_t background,
                           intptr_t id, bool clickable=true) {
  lv_obj_t *c = lv_obj_create(p);
  lv_obj_set_pos(c,x,y);
  lv_obj_set_size(c,w,h);

  lv_obj_remove_flag(c, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_set_style_bg_color(c,background,0);
  lv_obj_set_style_bg_opa(c,LV_OPA_COVER,0);
  lv_obj_set_style_border_color(c,C_LINE,0);
  lv_obj_set_style_border_width(c,1,0);
  lv_obj_set_style_radius(c,17,0);
  lv_obj_set_style_pad_all(c,4,0);

  label(c,eyebrow,6,8,C_MUTED);
  label(c,title,6,33,C_TEXT,true);
  label(c,status,6,62,accent,true);
  label(c,sub,6,90,C_MUTED);

  if (clickable) {
    lv_obj_add_flag(c,LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(c,action_event,LV_EVENT_CLICKED,(void*)id);
  }
  return c;
}

static void header(lv_obj_t *root, const char *title) {
  lv_obj_t *bar=lv_obj_create(root); lv_obj_set_pos(bar,0,0); lv_obj_set_size(bar,800,66);
  lv_obj_remove_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_color(bar,C_PANEL,0); lv_obj_set_style_bg_opa(bar,LV_OPA_COVER,0);
  lv_obj_set_style_border_width(bar,0,0); lv_obj_set_style_radius(bar,0,0);
  label(bar,"Noted.",20,0,C_ROSE_INK,true); label(bar,title,20,16,C_TEXT);
  make_button(bar,tr("Home","Thuis"),472,-5,86,38,page==PAGE_HOME?C_ROSE:C_BG,C_ROSE_INK,PAGE_HOME,nav_event);
  make_button(bar,tr("Activity","Activiteit"),564,-5,100,38,page==PAGE_ACTIVITY?C_ROSE:C_BG,C_ROSE_INK,PAGE_ACTIVITY,nav_event);
  make_button(bar,tr("Settings","Instellingen"),670,-5,98,38,page==PAGE_SETTINGS?C_ROSE:C_BG,C_ROSE_INK,PAGE_SETTINGS,nav_event);
}
static void nav_event(lv_event_t *e) { page=(Page)(intptr_t)lv_event_get_user_data(e); render(); }
static void open_detail(Station s) { detail=s; page=PAGE_DETAIL; render(); }
static void action_event(lv_event_t *e) {
  intptr_t id=(intptr_t)lv_event_get_user_data(e);
  if (id>=100 && id<=103) { open_detail((Station)(id-100)); return; }
  switch(id) {
    case 1: mail_collected=true; record_event("Mail collected","Post opgehaald","Manually confirmed - Demo home","Handmatig bevestigd - Demohuis"); break;
    case 2: bottles_returned=true; record_event("Bottles returned","Flessen ingeleverd","Crate marked as emptied","Krat als geleegd gemarkeerd"); break;
    case 3: milo_fed=!milo_fed; record_event(milo_fed?"Breakfast for Milo":"Milo feeding reset",milo_fed?"Milo gevoerd":"Voeren van Milo hersteld","Food bowl update","Update voerbak"); break;
    case 4: milo_walked=!milo_walked; record_event(milo_walked?"A good morning walk":"Milo walk reset",milo_walked?"Milo uitgelaten":"Wandeling van Milo hersteld","Walk manually updated","Wandeling handmatig bijgewerkt"); break;
    case 5: gft_outside=!gft_outside; record_event(gft_outside?"GFT put outside":"GFT returned to its spot",gft_outside?"GFT buiten gezet":"GFT teruggezet","Container position changed","Containerpositie gewijzigd"); break;
    case 6: dutch=!dutch; break;
    case 7: dark_mode=!dark_mode; break;
    case 8: notifications=!notifications; break;
    case 9: text_scale=(text_scale+1)%3; break;
    case 10: member_count++; if(member_count>5) member_count=1; break;
    case 11: station_enabled[ST_MILO]=!station_enabled[ST_MILO]; break;
    case 12: station_enabled[ST_MAIL]=!station_enabled[ST_MAIL]; break;
    case 13: station_enabled[ST_BOTTLES]=!station_enabled[ST_BOTTLES]; break;
    case 14: station_enabled[ST_TRASH]=!station_enabled[ST_TRASH]; break;
    case 15: gft_shown=!gft_shown; break;
    case 16: pmd_shown=!pmd_shown; break;
    case 17: rest_shown=!rest_shown; break;
    case 18: paper_shown=!paper_shown; break;
    case 19: activity_filter=FILTER_ALL; page=PAGE_ACTIVITY; break;
    case 20: activity_filter=FILTER_HOME; page=PAGE_ACTIVITY; break;
    case 21: activity_filter=FILTER_MILO; page=PAGE_ACTIVITY; break;
    case 22: mail_collected=false; break;
    case 23: bottles_returned=false; break;
    case 24: page=PAGE_HOME; break;
    case 25: page=PAGE_WIFI; break;
    case 26: page=PAGE_SETTINGS; break;
    case 27: page=PAGE_DOCKING_STATIONS; break;
  }
  render();
}

static void add_battery_indicator(lv_obj_t *card, int battery, int x) {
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
  header(root,tr("A little closer to home.","Een beetje dichter bij thuis."));
  label(root,tr("Your home, in the loop","Thuis, op de hoogte"),40,82,C_TEXT,true);
  char greeting[100]; snprintf(greeting,sizeof(greeting),"%s",tr("Your home's little updates, all in one place.","Alle kleine updates van thuis op één plek."));
  label(root,greeting,40,107,C_MUTED);
  int attention=(!mail_collected&&station_enabled[ST_MAIL])+(!bottles_returned&&station_enabled[ST_BOTTLES]);
  char summary[120]; snprintf(summary,sizeof(summary),"%s",attention?tr("A couple of little things need attention","Een paar dingen vragen aandacht"):tr("Everything's taken care of. Enjoy a little peace of mind.","Alles is geregeld. Geniet van de rust."));
  lv_obj_t *banner=lv_obj_create(root); lv_obj_set_pos(banner,24,132); lv_obj_set_size(banner,752,48);
  lv_obj_remove_flag(banner, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_color(banner,C_ROSE,0); lv_obj_set_style_bg_opa(banner,LV_OPA_COVER,0); lv_obj_set_style_radius(banner,13,0); lv_obj_set_style_border_width(banner,0,0);
  label(banner,summary,14,-4,C_ROSE_INK,true);
  if(station_enabled[ST_MILO]) {
    lv_obj_t *milo_card = make_card(root,24,192,362,130,
    tr("MILO'S DAY","MILO'S DAG"),
    tr("Happy dog, happy home","Blije hond, fijn thuis"),
    milo_fed&&milo_walked
      ?tr("Fed & walked","Gevoerd & uitgelaten")
      :tr("Needs a little care","Heeft wat aandacht nodig"),
    tr("Food bowl and leash docking stations","Dockingstations bij voerbak en riem"),
    milo_fed&&milo_walked?C_SAGE_INK:C_AMBER_INK,
    milo_fed&&milo_walked?C_SAGE:C_AMBER,
    100+ST_MILO);
    add_battery_indicator(milo_card, station_battery[ST_MILO], 310);
  }
  if(station_enabled[ST_MAIL]) {
    lv_obj_t *mail_card = make_card(root,402,192,374,130,
    tr("MAILBOX","BRIEVENBUS"),
    tr("A little something for you","Er ligt iets voor je klaar"),
    mail_collected?tr("All collected","Alles opgehaald"):tr("You've got mail","Je hebt post"),
    mail_collected?tr("Nothing waiting outside","Er ligt geen post meer"):tr("Arrived at 10:42 AM","Bezorgd om 10:42"),
    mail_collected?C_SAGE_INK:C_AMBER_INK,
    mail_collected?C_SAGE:C_AMBER,
    100+ST_MAIL);
    add_battery_indicator(mail_card, station_battery[ST_MAIL], 322);
  }

  if(station_enabled[ST_BOTTLES]) {
    lv_obj_t *bottles_card = make_card(root,24,335,362,130,
      tr("BOTTLE CRATE","STATIEGELDKRAT"),
      tr("Little returns add up","Alle beetjes helpen"),
      bottles_returned?tr("Plenty of space","Genoeg ruimte"):tr("Almost full - 80%","Bijna vol - 80%"),
      bottles_returned?tr("Crate is empty","Het krat is leeg"):tr("Time for a return trip soon","Binnenkort even inleveren"),
      bottles_returned?C_SAGE_INK:C_AMBER_INK,
    bottles_returned?C_SAGE:C_AMBER,
    100+ST_BOTTLES);
    add_battery_indicator(bottles_card, station_battery[ST_BOTTLES], 310);
  }

  if(station_enabled[ST_TRASH]) {
    lv_color_t trash_bg;
    lv_color_t trash_ink;
    const char *trash_status;
    const char *trash_detail;

    if(days_until_collection < 0) {
      trash_bg = C_RED;
      trash_ink = C_RED_INK;
      trash_status = tr("Collection overdue","Inzameling verlopen");
      trash_detail = tr("The bin still needs collecting","De container moet nog geleegd worden");
    }
    else if(days_until_collection <= 2) {
      trash_bg = C_AMBER;
      trash_ink = C_AMBER_INK;
      trash_status = tr("Collection approaching","Inzameling binnenkort");
      trash_detail = tr("Prepare your bin","Zet je container klaar");
    }
    else {
      trash_bg = C_SAGE;
      trash_ink = C_SAGE_INK;
      trash_status = tr("All looking good","Alles in orde");
      trash_detail = tr("Next collection in 6 days","Volgende inzameling over 6 dagen");
    }

    lv_obj_t *trash_card = make_card(root,402,335,374,130,
      tr("TRASH CONTAINERS","AFVALCONTAINERS"),
      tr("A fresh start outside","Buiten weer opgeruimd"),
      trash_status,
      trash_detail,
      trash_ink,
      trash_bg,
      100+ST_TRASH);
    add_battery_indicator(trash_card, station_battery[ST_TRASH], 322);
  }
}
static void render_detail(lv_obj_t *root) {
  const char *title=""; const char *subtitle=""; const char *status=""; const char *reading=""; const char *desc=""; lv_color_t accent=C_SAGE_INK;
  if(detail==ST_MILO){title=tr("Milo's day","Milo's dag");subtitle=tr("Happy dog, happy home","Blije hond, fijn thuis");status=(milo_fed&&milo_walked)?tr("All taken care of","Helemaal verzorgd"):tr("Needs a little care","Heeft wat aandacht nodig");reading=tr("Fed at 8:30 AM · Walked at 7:45 AM","Gevoerd om 08:30 · Uitgelaten om 07:45");desc=tr("Milo's food bowl and leash docking stations keep you in the loop. His last walk was 32 minutes.","De dockingstations bij Milo's voerbak en riem houden je op de hoogte. Zijn laatste wandeling duurde 32 minuten.");accent=C_AMBER_INK;}
  if(detail==ST_MAIL){title=tr("Mailbox","Brievenbus");subtitle=tr("A little something for you","Er ligt iets voor je klaar");status=mail_collected?tr("Mailbox is empty","De brievenbus is leeg"):tr("Ready to collect","Klaar om op te halen");reading=mail_collected?tr("Nothing waiting outside","Er ligt geen post meer"):tr("Arrived at 10:42 AM","Bezorgd om 10:42");desc=tr("The mailbox docking station detected a delivery. Take a look when you head outside.","Het dockingstation bij de brievenbus heeft post gedetecteerd. Kijk even als je naar buiten gaat.");accent=C_LILAC_INK;}
  if(detail==ST_BOTTLES){title=tr("Bottle crate","Statiegeldkrat");subtitle=tr("Little returns add up","Alle beetjes helpen");status=bottles_returned?tr("Plenty of space","Genoeg ruimte"):tr("Almost full · 80%","Bijna vol · 80%");reading=bottles_returned?tr("Crate is empty","Het krat is leeg"):tr("Time for a return trip soon","Binnenkort even inleveren");desc=tr("The crate's fill sensor estimates how much space is left for your deposit bottles.","Het dockingstation in het krat schat hoeveel ruimte er nog is voor je statiegeldflessen.");accent=C_SAGE_INK;}
  if(detail==ST_TRASH){title=tr("Trash containers","Afvalcontainers");subtitle=tr("A fresh start outside","Buiten weer opgeruimd");status=tr("Emptied yesterday","Gisteren geleegd");reading=tr("Next collection in 6 days","Volgende inzameling over 6 dagen");desc=tr("Pickup and bin position are simulated. No calendar is connected.","Inzameling en containerpositie zijn gesimuleerd. Er is geen kalender gekoppeld.");accent=C_AMBER_INK;}
  header(root,title); make_button(root,tr("‹ Back to overview","‹ Terug naar overzicht"),24,78,190,36,C_ROSE,C_ROSE_INK,24);
  lv_obj_t *panel=lv_obj_create(root); lv_obj_set_pos(panel,24,128); lv_obj_set_size(panel,752,174); lv_obj_set_style_bg_color(panel,C_PANEL,0); lv_obj_set_style_bg_opa(panel,LV_OPA_COVER,0); lv_obj_set_style_border_color(panel,C_LINE,0); lv_obj_set_style_border_width(panel,1,0); lv_obj_set_style_radius(panel,18,0);
  lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
  label(panel,title,18,15,C_TEXT,true); label(panel,subtitle,18,42,C_MUTED); label(panel,status,18,76,accent,true); label(panel,reading,18,103,C_TEXT); label(panel,desc,18,132,C_MUTED);
  if(detail==ST_MILO){make_button(root,milo_fed?tr("Undo feeding","Voeren ongedaan"):tr("Fed Milo","Milo gevoerd"),24,322,170,42,C_AMBER,C_AMBER_INK,3);make_button(root,milo_walked?tr("Undo walk","Wandeling ongedaan"):tr("Walked Milo","Milo uitgelaten"),205,322,170,42,C_AMBER,C_AMBER_INK,4);}
  if(detail==ST_MAIL) make_button(root,mail_collected?tr("Reset demo","Demo herstellen"):tr("Mark mail as collected","Markeer post als opgehaald"),24,322,250,42,C_LILAC,C_LILAC_INK,mail_collected?22:1);
  if(detail==ST_BOTTLES) make_button(root,bottles_returned?tr("Reset demo","Demo herstellen"):tr("Mark bottles as returned","Markeer flessen als ingeleverd"),24,322,270,42,C_SAGE,C_SAGE_INK,bottles_returned?23:2);
  if(detail==ST_TRASH){
    label(root,tr("Bin types & placement","Containertypen en positie"),24,316,C_TEXT,true);
    char a[24],b[24],c[32],d[24];
    snprintf(a,sizeof(a),"%s%s",gft_shown?"ON ":"OFF ","GFT");
    snprintf(b,sizeof(b),"%sPMD",pmd_shown?"ON ":"OFF ");
    snprintf(c,sizeof(c),"%s%s",rest_shown?"ON ":"OFF ",tr("General waste","Restafval"));
    snprintf(d,sizeof(d),"%s%s",paper_shown?"ON ":"OFF ",tr("Paper","Papier"));
    make_button(root,a,24,344,105,38,gft_shown?C_SAGE:C_BG,C_SAGE_INK,15);
    make_button(root,b,138,344,105,38,pmd_shown?C_SAGE:C_BG,C_SAGE_INK,16);
    make_button(root,c,252,344,145,38,rest_shown?C_SAGE:C_BG,C_SAGE_INK,17);
    make_button(root,d,406,344,105,38,paper_shown?C_SAGE:C_BG,C_SAGE_INK,18);
    make_button(root,gft_outside?tr("At the curb","Aan de straat"):tr("Still in its spot","Op zijn plek"),24,391,190,36,C_AMBER,C_AMBER_INK,5);
  }
  label(root,tr("Simulated docking station · Battery 86% · Connected","Gesimuleerd dockingstation · Batterij 86% · Verbonden"),24,447,C_MUTED);
}

static void render_activity(lv_obj_t *root) {
  header(root,tr("The little moments","De kleine momenten"));

  label(root,tr("Activity journal","Activiteitenlogboek"),24,80,C_TEXT,true);
  label(root,tr("A little record of what has been happening.","Een overzicht van wat er thuis gebeurt."),24,103,C_MUTED);

  lv_obj_t *today_card = lv_obj_create(root);
  lv_obj_set_pos(today_card,24,132);
  lv_obj_set_size(today_card,362,52);
  lv_obj_remove_flag(today_card,LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_color(today_card,C_ROSE,0);
  lv_obj_set_style_bg_opa(today_card,LV_OPA_COVER,0);
  lv_obj_set_style_border_width(today_card,0,0);
  lv_obj_set_style_radius(today_card,12,0);

  char count_text[32];
  snprintf(count_text,sizeof(count_text),"%d entries",activity_count);

  label(today_card,tr("TODAY'S ACTIVITY","ACTIVITEIT VANDAAG"),12,-10,C_ROSE_INK,true);
  label(today_card,count_text,12,10,C_ROSE_INK,true);

  lv_obj_t *latest_card = lv_obj_create(root);
  lv_obj_set_pos(latest_card,402,132);
  lv_obj_set_size(latest_card,374,52);
  lv_obj_remove_flag(latest_card,LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_color(latest_card,C_PANEL,0);
  lv_obj_set_style_bg_opa(latest_card,LV_OPA_COVER,0);
  lv_obj_set_style_border_color(latest_card,C_LINE,0);
  lv_obj_set_style_border_width(latest_card,1,0);
  lv_obj_set_style_radius(latest_card,12,0);

  label(latest_card,tr("LATEST UPDATE","LAATSTE UPDATE"),12,-10,C_MUTED,true);

  if(activity_count > 0) {
    label(latest_card,activities[0].time,12,10,C_TEXT,true);
  }

  make_button(root,tr("All","Alles"),24,195,92,32,
    activity_filter==FILTER_ALL?C_ROSE:C_PANEL,C_ROSE_INK,19);

  make_button(root,tr("Home","Thuis"),124,195,92,32,
    activity_filter==FILTER_HOME?C_ROSE:C_PANEL,C_ROSE_INK,20);

  make_button(root,"Milo",224,195,92,32,
    activity_filter==FILTER_MILO?C_ROSE:C_PANEL,C_ROSE_INK,21);

  label(root,tr("RECENT ENTRIES","RECENTE GEBEURTENISSEN"),24,235,C_MUTED,true);

  lv_obj_t *activity_list = lv_obj_create(root);
  lv_obj_set_pos(activity_list,24,255);
  lv_obj_set_size(activity_list,752,180);

  lv_obj_set_style_bg_opa(activity_list,LV_OPA_TRANSP,0);
  lv_obj_set_style_border_width(activity_list,0,0);
  lv_obj_set_style_pad_all(activity_list,0,0);

  lv_obj_add_flag(activity_list,LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(activity_list,LV_DIR_VER);
  lv_obj_set_scrollbar_mode(activity_list,LV_SCROLLBAR_MODE_AUTO);

  int visible_count = 0;

  for(int i = 0; i < activity_count; i++) {

    if(activity_filter != FILTER_ALL &&
       activity_filter != activities[i].category) {
      continue;
    }

    lv_obj_t *r = lv_obj_create(activity_list);
    lv_obj_set_pos(r,0,visible_count*64);
    lv_obj_set_size(r,752,60);

    lv_obj_remove_flag(r,LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_set_style_bg_color(r,C_PANEL,0);
    lv_obj_set_style_bg_opa(r,LV_OPA_COVER,0);
    lv_obj_set_style_border_color(r,C_LINE,0);
    lv_obj_set_style_border_width(r,1,0);
    lv_obj_set_style_radius(r,10,0);

    label(r,activities[i].time,12,-5,C_ROSE_INK,true);
    label(r,activities[i].date,12,14,C_MUTED);

    label(r,activities[i].event,125,-6,C_TEXT,true);
    label(r,activities[i].detail,125,13,C_MUTED);

    visible_count++;
  }

  if(visible_count == 0) {
    label(root,tr("No activity to show yet.","Nog geen activiteit om weer te geven."),24,270,C_MUTED);
  }

  label(root,tr("Demo activity - Not connected to live sensors","Demoactiviteit - Niet verbonden met echte sensoren"),24,454,C_MUTED);
}

static void setting_row(lv_obj_t *root,int y,const char *name,const char *value,int id,lv_color_t tint=C_ROSE){
  lv_obj_t *r=lv_obj_create(root);lv_obj_set_pos(r,24,y);lv_obj_set_size(r,752,58);lv_obj_set_style_bg_color(r,C_PANEL,0);lv_obj_set_style_bg_opa(r,LV_OPA_COVER,0);lv_obj_set_style_border_color(r,C_LINE,0);lv_obj_set_style_border_width(r,1,0);lv_obj_set_style_radius(r,10,0);
  lv_obj_remove_flag(r, LV_OBJ_FLAG_SCROLLABLE);
  label(r,name,12,1,C_TEXT,true);make_button(r,value,535,-10,180,32,tint,C_ROSE_INK,id);
}

static void setting_navigation_row(lv_obj_t *root, int y, const char *name,
                                   const char *description, int id) {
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
  lv_obj_add_event_cb(r, action_event, LV_EVENT_CLICKED, (void *)(intptr_t)id);
}

// static void wifi_scan_event(lv_event_t *e) {
//   (void)e;
//   wifi_password_entry = false;
//   wifi_selected_ssid[0] = '\0';
//   wifi_ui_message[0] = '\0';
//   if (!startWiFiScan()) {
//     snprintf(wifi_ui_message, sizeof(wifi_ui_message), "%s",
//              tr("A scan is already running.", "Er wordt al gezocht."));
//   }
//   last_wifi_scan_state = getWiFiScanState();
//   render();
// }

// static void wifi_network_event(lv_event_t *e) {
//   int index = (int)(intptr_t)lv_event_get_user_data(e);
//   WiFiNetworkInfo network;
//   if (!getWiFiNetwork(index, network)) return;

//   snprintf(wifi_selected_ssid, sizeof(wifi_selected_ssid), "%s", network.ssid.c_str());
//   wifi_password_entry = true;
//   wifi_ui_message[0] = '\0';
//   render();
// }

// static void wifi_cancel_password_event(lv_event_t *e) {
//   (void)e;
//   wifi_password_entry = false;
//   wifi_selected_ssid[0] = '\0';
//   render();
// }

// static void wifi_keyboard_event(lv_event_t *e) {
//   lv_event_code_t code = lv_event_get_code(e);
//   if (code == LV_EVENT_CANCEL) {
//     wifi_password_entry = false;
//     wifi_selected_ssid[0] = '\0';
//     render();
//     return;
//   }
//   if (code != LV_EVENT_READY) return;

//   lv_obj_t *textarea = (lv_obj_t *)lv_event_get_user_data(e);
//   const char *password = lv_textarea_get_text(textarea);
//   connectToWiFi(wifi_selected_ssid, password);

//   wifi_password_entry = false;
//   wifi_ui_connecting = true;
//   wifi_connect_started_at = millis();
//   snprintf(wifi_ui_message, sizeof(wifi_ui_message), "%s",
//            tr("Connecting...", "Verbinden..."));
//   render();
// }

// static void pair_station_event(lv_event_t *e) {
//     (void)e;

//     // int count = getDiscoveredSenderCount();

//     // if (count <= 0) {
//     //     Serial.println("No discovered sender available.");
//     //     return;
//     // }

//     // Use the most recently discovered sender.
//     uint8_t senderMAC[6];

//     // if (!getDiscoveredSenderMAC(count - 1, senderMAC)) {
//     //     Serial.println("Could not retrieve sender MAC.");
//     //     return;
//     // }

//     // // Get the display's current radio channel.
//     // uint8_t preferredChannel;

//     // if (!getWiFiRadioChannel(preferredChannel)) {
//     //     Serial.println("Could not retrieve radio channel.");
//     //     return;
//     // }
//     uint8_t preferredChannel;

//     if (!getPreferredWiFiChannel(preferredChannel)) {
//         Serial.println("Preferred Wi-Fi channel unavailable.");
//         return;
//     }

//     // Prepare the message.
//     channel_message_t message;
//     message.type = MSG_CHANNEL_PREFERENCE;
//     message.preferredChannel = preferredChannel;

//     // Register the sender as a peer if necessary.
//     // esp_now_peer_info_t peer = {};
//     // memcpy(peer.peer_addr, senderMAC, 6);
//     // peer.channel = 0;  // Use the radio's current channel.
//     // peer.ifidx = WIFI_IF_STA;
//     // peer.encrypt = false;

//     // if (esp_now_is_peer_exist(senderMAC)) {
//     //     esp_err_t result = esp_now_mod_peer(&peer);

//     //     if (result != ESP_OK) {
//     //         Serial.printf(
//     //             "Could not update ESP-NOW peer: %s\n",
//     //             esp_err_to_name(result)
//     //         );
//     //         return;
//     //     }
//     // } else {
//     //     esp_err_t result = esp_now_add_peer(&peer);

//     //     if (result != ESP_OK) {
//     //         Serial.printf(
//     //             "Could not add ESP-NOW peer: %s\n",
//     //             esp_err_to_name(result)
//     //         );
//     //         return;
//     //     }
//     // }

//     // Send the channel preference.
//     // esp_err_t result = esp_now_send(
//     //     senderMAC,
//     //     (uint8_t *)&message,
//     //     sizeof(message)
//     // );

//     // if (result == ESP_OK) {
//     //     Serial.printf(
//     //         "Channel preference sent to %02X:%02X:%02X:%02X:%02X:%02X | Channel: %u\n",
//     //         senderMAC[0], senderMAC[1], senderMAC[2],
//     //         senderMAC[3], senderMAC[4], senderMAC[5],
//     //         preferredChannel
//     //     );
//     // } else {
//     //     Serial.printf(
//     //         "ESP-NOW send failed: %s\n",
//     //         esp_err_to_name(result)
//     //     );
//     // }
// }

// static void stop_sweep_event(lv_event_t *e) {
//     (void)e;

//     Serial.println("Stopping channel sweep.");

//     setWiFiIdle(false);
// }

static void placeholder_event(lv_event_t *e);

// static void render_wifi(lv_obj_t *root) {
//   header(root, tr("Wi-Fi connection", "Wi-Fi-verbinding"));

//   make_button(root, tr("‹ Back to settings", "‹ Terug naar instellingen"),
//               24, 78, 205, 40, C_ROSE, C_ROSE_INK, 26);

//   const bool connected = WiFi.status() == WL_CONNECTED;
//   char status_line[120];
//   if (connected) {
//     snprintf(status_line, sizeof(status_line), "%s · %s",
//              tr("Connected to", "Verbonden met"), WiFi.SSID().c_str());
//   } else if (wifi_ui_connecting) {
//     snprintf(status_line, sizeof(status_line), "%s", tr("Connecting...", "Verbinden..."));
//   } else {
//     snprintf(status_line, sizeof(status_line), "%s", tr("Not connected", "Niet verbonden"));
//   }

//   lv_obj_t *status_card = lv_obj_create(root);
//   lv_obj_set_pos(status_card, 24, 130);
//   lv_obj_set_size(status_card, 752, 62);
//   lv_obj_remove_flag(status_card, LV_OBJ_FLAG_SCROLLABLE);
//   lv_obj_set_style_bg_color(status_card, C_PANEL, 0);
//   lv_obj_set_style_bg_opa(status_card, LV_OPA_COVER, 0);
//   lv_obj_set_style_border_color(status_card, C_LINE, 0);
//   lv_obj_set_style_border_width(status_card, 1, 0);
//   lv_obj_set_style_radius(status_card, 12, 0);
//   label(status_card, status_line, 14, 7, connected ? C_SAGE_INK : C_AMBER_INK, true);

//   if (connected) {
//     char ip_line[80];
//     snprintf(ip_line, sizeof(ip_line), "IP: %s", WiFi.localIP().toString().c_str());
//     label(status_card, ip_line, 14, 32, C_MUTED);
//   } else {
//     label(status_card, tr("Saved network reconnects automatically when available.",
//                           "Opgeslagen netwerk wordt automatisch opnieuw verbonden."),
//           14, 32, C_MUTED);
//   }

//   if (wifi_password_entry) {
//     char prompt[100];
//     snprintf(prompt, sizeof(prompt), "%s %s",
//              tr("Enter password for", "Voer wachtwoord in voor"), wifi_selected_ssid);
//     label(root, prompt, 25, 202, C_TEXT, true);

//     lv_obj_t *textarea = lv_textarea_create(root);
//     lv_obj_set_pos(textarea, 24, 232);
//     lv_obj_set_size(textarea, 430, 42);
//     lv_textarea_set_one_line(textarea, true);
//     lv_textarea_set_password_mode(textarea, true);
//     lv_textarea_set_placeholder_text(textarea, tr("Wi-Fi password", "Wi-Fi-wachtwoord"));
//     lv_obj_set_style_bg_color(textarea, C_PANEL, 0);
//     lv_obj_set_style_text_color(textarea, C_TEXT, 0);
//     lv_obj_set_style_border_color(textarea, C_LINE, 0);

//     make_button(root, tr("Cancel", "Annuleren"), 470, 232, 130, 42,
//                 C_BG, C_ROSE_INK, 0, wifi_cancel_password_event);

//     // lv_obj_t *keyboard = lv_keyboard_create(root);
//     // lv_obj_set_pos(keyboard, 24, 284);
//     // lv_obj_set_size(keyboard, 752, 184);
//     lv_obj_t *keyboard = lv_keyboard_create(root);

//     lv_obj_set_align(keyboard, LV_ALIGN_BOTTOM_MID);
//     lv_obj_set_size(keyboard, lv_pct(100), lv_pct(40));

//     lv_keyboard_set_textarea(keyboard, textarea);
//     lv_keyboard_set_mode(keyboard, LV_KEYBOARD_MODE_TEXT_LOWER);


//     // Serial.println("After set_size:");
//     // Serial.printf("Width: %d\n", (int)lv_obj_get_width(keyboard));
//     // Serial.printf("Height: %d\n", (int)lv_obj_get_height(keyboard));
//     // Serial.printf("Keyboard pointer: %p\n", keyboard);

//     // if (keyboard != NULL) {
//     //     Serial.printf("Position: %d, %d\n",
//     //         (int)lv_obj_get_x(keyboard),
//     //         (int)lv_obj_get_y(keyboard));

//     //     Serial.printf("Size: %d x %d\n",
//     //         (int)lv_obj_get_width(keyboard),
//     //         (int)lv_obj_get_height(keyboard));

//     //     Serial.printf("Children: %d\n",
//     //         (int)lv_obj_get_child_count(keyboard));

//     //     Serial.printf("Hidden: %d\n",
//     //         (int)lv_obj_has_flag(keyboard, LV_OBJ_FLAG_HIDDEN));
//     // }
//     // lv_keyboard_set_mode(keyboard, LV_KEYBOARD_MODE_TEXT_LOWER);
//     // lv_keyboard_set_textarea(keyboard, textarea);
//     lv_obj_add_event_cb(keyboard, wifi_keyboard_event, LV_EVENT_READY, textarea);
//     lv_obj_add_event_cb(keyboard, wifi_keyboard_event, LV_EVENT_CANCEL, textarea);
//     return;
//   }

//   label(root, tr("Available networks", "Beschikbare netwerken"), 24, 210, C_TEXT, true);
//   make_button(root, tr("Scan again", "Opnieuw zoeken"), 625, 199, 151, 38,
//               C_ROSE, C_ROSE_INK, 0, wifi_scan_event);
//   if (wifi_ui_message[0] != '\0') {
//     label(root, wifi_ui_message, 25, 238, wifi_ui_connecting ? C_AMBER_INK : C_RED_INK);
//   }

//   WiFiScanState scanState = getWiFiScanState();
//   if (scanState == WIFI_SCAN_RUNNING) {
//     label(root, tr("Searching...", "Zoeken..."), 25, 260, C_MUTED);
//   } else if (scanState == HUB_WIFI_SCAN_ERROR) {
//     label(root, tr("Could not scan for networks. Try again.",
//                    "Netwerken zoeken is mislukt. Probeer opnieuw."), 25, 260, C_RED_INK);
//   } else if (scanState == HUB_WIFI_SCAN_DONE) {
//     int count = getWiFiNetworkCount();
//     if (count == 0) {
//       label(root, tr("No networks found. Try scanning again.",
//                      "Geen netwerken gevonden. Zoek opnieuw."), 25, 260, C_MUTED);
//     }

//     int shown = count > 5 ? 5 : count;
//     for (int i = 0; i < shown; i++) {
//       WiFiNetworkInfo network;
//       if (!getWiFiNetwork(i, network)) continue;
//       char rowText[100];
//       const char *security = network.secured ? "  [locked]" : "  [open]";
//       snprintf(rowText, sizeof(rowText), "%s%s     %ld dBm",
//                network.ssid.c_str(), security, (long)network.rssi);
//       int listY = wifi_ui_message[0] != '\0' ? 270 : 250;
//       make_button(root, rowText, 24, listY + i * 39, 752, 34,
//                   C_PANEL, C_TEXT, i, wifi_network_event);
//     }
//     if (count > 5) {
//       label(root, tr("Showing the five strongest networks.",
//                      "De vijf sterkste netwerken worden getoond."), 25, 463, C_MUTED);
//     }
//   } else {
//     label(root, tr("Tap Scan to find nearby Wi-Fi networks.",
//                    "Tik op Zoeken om wifi-netwerken in de buurt te vinden."), 25, 260, C_MUTED);
//   }
// }

static void render_wifi(lv_obj_t *root) {
    header(root, tr("Wi-Fi connection", "Wi-Fi-verbinding"));

    make_button(root, tr("‹ Back to settings", "‹ Terug naar instellingen"),
                24, 78, 205, 40, C_ROSE, C_ROSE_INK, 26);

    lv_obj_t *status_card = lv_obj_create(root);
    lv_obj_set_pos(status_card, 24, 130);
    lv_obj_set_size(status_card, 752, 62);
    lv_obj_remove_flag(status_card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(status_card, C_PANEL, 0);
    lv_obj_set_style_bg_opa(status_card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(status_card, C_LINE, 0);
    lv_obj_set_style_border_width(status_card, 1, 0);
    lv_obj_set_style_radius(status_card, 12, 0);

    label(status_card,
          tr("Wi-Fi setup interface currently inactive",
             "Wi-Fi-installatie momenteel inactief"),
          14, 7, C_AMBER_INK, true);

    label(status_card,
          tr("Network configuration will be handled separately.",
             "Netwerkconfiguratie wordt apart geregeld."),
          14, 32, C_MUTED);

    label(root, tr("Available networks", "Beschikbare netwerken"),
          24, 210, C_TEXT, true);

    make_button(root, tr("Scan again", "Opnieuw zoeken"),
                625, 199, 151, 38,
                C_ROSE, C_ROSE_INK, 0, placeholder_event);

    label(root,
          tr("Network scanning is currently disabled.",
             "Netwerken zoeken is momenteel uitgeschakeld."),
          25, 260, C_MUTED);
}

static void render_settings(lv_obj_t *root) {
  header(root,tr("Make yourself at home.","Voel je thuis."));

  lv_obj_t *content = lv_obj_create(root);
  lv_obj_set_pos(content,0,66);
  lv_obj_set_size(content,800,414);

  lv_obj_set_style_bg_opa(content,LV_OPA_TRANSP,0);
  lv_obj_set_style_border_width(content,0,0);
  lv_obj_set_style_pad_all(content,0,0);

  lv_obj_add_flag(content,LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(content,LV_DIR_VER);
  lv_obj_set_scrollbar_mode(content,LV_SCROLLBAR_MODE_AUTO);

  label(content,tr("Settings","Instellingen"),24,8,C_TEXT,true);

  setting_row(content,45,tr("Language","Taal"),
    dutch?"Nederlands":"English",6);

  setting_row(content,120,tr("Appearance","Weergave"),
    dark_mode?tr("Dark mode","Donkere modus"):tr("Light mode","Lichte modus"),7);

  setting_row(content,195,tr("Text size","Tekstgrootte"),
    text_scale==0?tr("Standard","Standaard"):text_scale==1?tr("Large","Groot"):tr("Extra large","Extra groot"),9);

  setting_row(content,270,tr("In-app alerts","Meldingen in de app"),
    notifications?tr("Enabled","Ingeschakeld"):tr("Paused","Gepauzeerd"),8);

  setting_row(content,345,tr("Household members","Huisgenoten"),
    member_count==1?"1 member":member_count==2?"2 members":member_count==3?"3 members":member_count==4?"4 members":"5 members",10);

  // setting_navigation_row(content, 420, tr("Wi-Fi connection", "Wi-Fi-verbinding"),
  //   WiFi.status() == WL_CONNECTED ? tr("Connected · Manage network", "Verbonden · Netwerk beheren")
  //                                 : tr("Not connected · Set up a network", "Niet verbonden · Netwerk instellen"), 25);

  setting_navigation_row(content, 420,
        tr("Wi-Fi connection", "Wi-Fi-verbinding"),
        tr("Setup interface · Inactive", "Installatie-interface · Inactief"),
        25);

  setting_navigation_row(content, 495,
    tr("Add docking stations", "Dockingstations toevoegen"),
    tr("Connect new docking stations to your home",
       "Verbind nieuwe dockingstations met je huis"),
    27);

  label(content,tr("Connected docking stations · Tap to enable/disable",
    "Verbonden dockingstations · Tik om in/uit te schakelen"),
    24,570,C_TEXT,true);

  char station_labels[4][32];

  snprintf(station_labels[0],sizeof(station_labels[0]),"Milo %s",station_enabled[0]?"ON":"OFF");
  snprintf(station_labels[1],sizeof(station_labels[1]),"%s %s",tr("Mailbox","Brievenbus"),station_enabled[1]?"ON":"OFF");
  snprintf(station_labels[2],sizeof(station_labels[2]),"%s %s",tr("Bottles","Krat"),station_enabled[2]?"ON":"OFF");
  snprintf(station_labels[3],sizeof(station_labels[3]),"%s %s",tr("Trash","Afval"),station_enabled[3]?"ON":"OFF");

  make_button(content,station_labels[0],24,600,170,38,station_enabled[0]?C_SAGE:C_BG,C_SAGE_INK,11);
  make_button(content,station_labels[1],204,600,170,38,station_enabled[1]?C_SAGE:C_BG,C_SAGE_INK,12);
  make_button(content,station_labels[2],384,600,170,38,station_enabled[2]?C_SAGE:C_BG,C_SAGE_INK,13);
  make_button(content,station_labels[3],564,600,170,38,station_enabled[3]?C_SAGE:C_BG,C_SAGE_INK,14);

  label(content,tr("Demo prototype · Sensor data is simulated · Works offline",
    "Demoprototype · Sensordata is gesimuleerd · Werkt offline"),
    24,655,C_MUTED);
}

static void placeholder_event(lv_event_t *e) {
  (void)e;
}

// static void docking_wifi_toggle_event(lv_event_t *e) {
//     (void)e;

//     if (!isWiFiIdle()) {
//         setWiFiIdle(true);
//     }

//     render();
// }

static void docking_wifi_toggle_event(lv_event_t *e) {
    (void)e;

    render();
}

// static void docking_wifi_toggle_event(lv_event_t *e) {
//     (void)e;

//     setWiFiIdle(!isWiFiIdle());
//     render();
// }

// static void render_docking_stations(lv_obj_t *root) {
//   header(root, tr("Add docking stations",
//                   "Dockingstations toevoegen"));

//   label(root,
//         tr("Connect new docking stations to your home.",
//            "Verbind nieuwe dockingstations met je huis."),
//         24, 105, C_TEXT, true);

//   label(root,
//         tr("You can add and manage your docking stations here.",
//            "Hier kun je dockingstations toevoegen en beheren."),
//         24, 135, C_MUTED);

//   make_button(root,
//       tr("Start pairing", "Koppelen starten"),
//       24, 205, 260, 48,
//       C_ROSE, C_ROSE_INK,
//       0, placeholder_event);
// }

// static void render_docking_stations(lv_obj_t *root) {

//     header(root, tr("Add docking stations",
//                     "Dockingstations toevoegen"));

//     label(root,
//           tr("Connect new docking stations to your home.",
//              "Verbind nieuwe dockingstations met je huis."),
//           24, 105, C_TEXT, true);

//     const bool paused = isChannelSweepPaused();
//     const bool sweeping = isWiFiIdle();

//     label(root,
//           tr("Wi-Fi radio status",
//              "Wi-Fi-radiostatus"),
//           24, 165, C_TEXT, true);

//     if (paused) {
//         label(root,
//               tr("Sender found! Sweep paused.",
//                  "Zender gevonden! Scan gepauzeerd."),
//               24, 195, C_SAGE_INK, true);
//     } else if (sweeping) {
//         label(root,
//               tr("Sweeping channels...",
//                  "Kanalen doorzoeken..."),
//               24, 195, C_AMBER_INK, true);
//     } else if (WiFi.status() == WL_CONNECTED) {
//         label(root,
//               tr("Connected to Wi-Fi",
//                  "Verbonden met Wi-Fi"),
//               24, 195, C_SAGE_INK, true);
//     } else {
//         label(root,
//               tr("Reconnecting to Wi-Fi...",
//                  "Opnieuw verbinden met Wi-Fi..."),
//               24, 195, C_AMBER_INK, true);
//     }

//     // Display all discovered MAC addresses.
//     // int count = getDiscoveredSenderCount();

//     // for (int i = 0; i < count; i++) {
//     //     uint8_t mac[6];

//     //     // if (getDiscoveredSenderMAC(i, mac)) {
//     //     //     char macText[48];

//     //     //     snprintf(
//     //     //         macText, sizeof(macText),
//     //     //         "%02X:%02X:%02X:%02X:%02X:%02X",
//     //     //         mac[0], mac[1], mac[2],
//     //     //         mac[3], mac[4], mac[5]
//     //     //     );

//     //     //     label(root, macText, 24, 230 + (i * 30), C_TEXT);
//     //     // }
//     // }

//     if (paused) {
//         make_button(root, tr("Pair station", "Station koppelen"),
//                     24, 370, 230, 48, C_ROSE, C_ROSE_INK, 0, pair_station_event);

//         make_button(root, tr("Continue", "Doorgaan"),
//                     285, 370, 230, 48, C_ROSE, C_ROSE_INK, 0, continue_sweep_event);

//         make_button(root, tr("Stop sweep", "Stop zoeken"),
//                     546, 370, 230, 48, C_ROSE, C_ROSE_INK, 0, stop_sweep_event);

//     } else if (!sweeping) {
//         make_button(
//             root,
//             tr("Start channel sweep", "Kanaalscan starten"),
//             24, 370, 280, 48,
//             C_ROSE, C_ROSE_INK,
//             0, docking_wifi_toggle_event
//         );
//     }

//     uint8_t channel;

//     if (getWiFiRadioChannel(channel)) {
//         char channelText[48];

//         snprintf(channelText, sizeof(channelText),
//                  "Radio channel: %u", channel);

//         label(root, channelText, 24, 430, C_TEXT);
//     }
// }

static void render_docking_stations(lv_obj_t *root) {

    header(root, tr("Add docking stations",
                    "Dockingstations toevoegen"));

    label(root,
          tr("Connect new docking stations to your home.",
             "Verbind nieuwe dockingstations met je huis."),
          24, 105, C_TEXT, true);

    label(root,
          tr("ESP-NOW communication is currently inactive.",
             "ESP-NOW-communicatie is momenteel inactief."),
          24, 165, C_MUTED);

    label(root,
          tr("Pairing controls are kept for future use.",
             "Koppelbediening blijft beschikbaar voor later."),
          24, 195, C_MUTED);

    make_button(root, tr("Pair station", "Station koppelen"),
                24, 370, 230, 48,
                C_ROSE, C_ROSE_INK, 0, placeholder_event);

    make_button(root, tr("Continue", "Doorgaan"),
                285, 370, 230, 48,
                C_ROSE, C_ROSE_INK, 0, placeholder_event);

    make_button(root, tr("Stop sweep", "Stop zoeken"),
                546, 370, 230, 48,
                C_ROSE, C_ROSE_INK, 0, placeholder_event);

    make_button(root, tr("Start channel sweep", "Kanaalscan starten"),
                24, 430, 280, 38,
                C_ROSE, C_ROSE_INK, 0, placeholder_event);
}


static void render() {
  colors(); lv_obj_t *root=lv_screen_active(); lv_obj_clean(root);
  lv_obj_set_style_bg_color(root,C_BG,0);lv_obj_set_style_bg_opa(root,LV_OPA_COVER,0);
  if(page==PAGE_HOME) render_home(root);
  else if(page==PAGE_ACTIVITY) render_activity(root);
  else if(page==PAGE_SETTINGS) render_settings(root);
  else if(page==PAGE_WIFI) render_wifi(root);
  else if(page==PAGE_DOCKING_STATIONS) render_docking_stations(root);
  else render_detail(root);
}

void display_init() {
    display_ready = setup_display_hardware();
    if (!display_ready) {
        return;
    }

    init_demo_activity();
    render();
}

// void display_loop() {
//     if (!display_ready) {
//         return;
//     }

//     serviceWiFi();

//     wl_status_t currentStatus = WiFi.status();
//     WiFiScanState currentScanState = getWiFiScanState();

//     static bool lastDockingSweepState = false;
//     static uint8_t lastDockingChannel = 0;
//     static bool lastDockingChannelValid = false;
//     static bool lastDockingPaused = false;

//     if (page == PAGE_DOCKING_STATIONS) {

//         bool sweeping = isWiFiIdle();

//         uint8_t channel;
//         bool channelValid = getWiFiRadioChannel(channel);

//         if (sweeping != lastDockingSweepState ||
//             channelValid != lastDockingChannelValid ||
//             (channelValid && channel != lastDockingChannel) ||
//             isChannelSweepPaused() != lastDockingPaused) {

//             lastDockingSweepState = sweeping;
//             lastDockingChannelValid = channelValid;
//             lastDockingPaused = isChannelSweepPaused();

//             if (channelValid) {
//                 lastDockingChannel = channel;
//             }

//             render();
//         }
//     }

//     // static wl_status_t lastDockingStatus = WL_IDLE_STATUS;
//     // static bool lastDockingIdle = false;
//     // static uint8_t lastDockingChannel = 0;
//     // static bool lastDockingChannelValid = false;
//     // static unsigned long lastDockingPrint = 0;

//     // if (page == PAGE_DOCKING_STATIONS) {
//     //     uint8_t channel;
//     //     bool channelValid = getWiFiRadioChannel(channel);
//     //     bool idle = isWiFiIdle();

//     //     if (currentStatus != lastDockingStatus ||
//     //         idle != lastDockingIdle ||
//     //         channelValid != lastDockingChannelValid ||
//     //         (channelValid && channel != lastDockingChannel)) {

//     //         lastDockingStatus = currentStatus;
//     //         lastDockingIdle = idle;
//     //         lastDockingChannelValid = channelValid;

//     //         if (channelValid) {
//     //             lastDockingChannel = channel;
//     //         }

//     //         render();
//     //     }

//     //     if (millis() - lastDockingPrint >= 2000) {
//     //         lastDockingPrint = millis();

//     //         Serial.printf(
//     //             "Wi-Fi: %s | Connection: %s | ",
//     //             idle ? "IDLE" : "ACTIVE",
//     //             currentStatus == WL_CONNECTED ? "CONNECTED" : "DISCONNECTED"
//     //         );

//     //         if (channelValid) {
//     //             Serial.printf("Radio channel: %u\n", channel);
//     //         }
//     //         else {
//     //             Serial.println("Radio channel unavailable");
//     //         }
//     //     }
//     // }

//     bool wifiUiChanged = false;
//     if (wifi_ui_connecting) {
//         if (currentStatus == WL_CONNECTED) {
//             wifi_ui_connecting = false;
//             snprintf(wifi_ui_message, sizeof(wifi_ui_message), "%s",
//                      tr("Connected successfully.", "Succesvol verbonden."));
//             wifiUiChanged = true;
//         } else if (millis() - wifi_connect_started_at > 20000UL) {
//             wifi_ui_connecting = false;
//             snprintf(wifi_ui_message, sizeof(wifi_ui_message), "%s",
//                      tr("Connection timed out. Check the password and try again.",
//                         "Verbinding verlopen. Controleer het wachtwoord en probeer opnieuw."));
//             wifiUiChanged = true;
//         }
//     }

//     if (page == PAGE_WIFI &&
//         (wifiUiChanged || currentStatus != last_wifi_status || currentScanState != last_wifi_scan_state)) {
//         last_wifi_status = currentStatus;
//         last_wifi_scan_state = currentScanState;
//         render();
//     }

//     lv_task_handler();
//     delay(5);
// }


void display_loop() {
    if (!display_ready) {
        return;
    }

    lv_task_handler();
    delay(5);
}