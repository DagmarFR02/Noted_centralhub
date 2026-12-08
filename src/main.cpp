// #include "display.h"
// #include "communication/wifi.h"
// #include "communication/espnow.h"

// // Noted - expanded offline LVGL prototype for Jingcai ESP32-8048S070C
// // All household readings are simulated. No Wi-Fi is required.
// // LVGL 9.x, 800x480 display.

// enum Page { PAGE_HOME, PAGE_ACTIVITY, PAGE_SETTINGS, PAGE_DETAIL };
// enum Station { ST_MILO, ST_MAIL, ST_BOTTLES, ST_TRASH };
// enum ActivityFilter { FILTER_ALL, FILTER_HOME, FILTER_MILO };

// static Page page = PAGE_HOME;
// static Station detail = ST_MILO;
// static ActivityFilter activity_filter = FILTER_ALL;
// static bool dutch = false;
// static bool dark_mode = false;
// static bool notifications = true;
// static bool mail_collected = false;
// static bool bottles_returned = false;
// static bool milo_fed = true;
// static bool milo_walked = true;
// static bool gft_shown = true, pmd_shown = true, rest_shown = true, paper_shown = false;
// static bool gft_outside = false;
// static bool station_enabled[4] = {true, true, true, true};
// static int member_count = 1;
// static int text_scale = 0;
// static int activity_count = 0;
// static char latest_event[96] = "Mail has arrived";
// static char latest_detail[96] = "Mailbox opened - Front garden";
// static char latest_time[24] = "10:42 AM";
// static int days_until_collection = 6;
// static int station_battery[4] = {
//   92, 48, 76, 35
// };

// // static lv_color_t C_BG, C_PANEL, C_TEXT, C_MUTED, C_LINE;
// // static const lv_color_t C_ROSE = lv_color_hex(0xF1E5EA);
// // static const lv_color_t C_ROSE_INK = lv_color_hex(0x80596D);
// // static const lv_color_t C_SAGE = lv_color_hex(0xE7EDDF);
// // static const lv_color_t C_SAGE_INK = lv_color_hex(0x526741);
// // static const lv_color_t C_LILAC = lv_color_hex(0xE9EAF7);
// // static const lv_color_t C_LILAC_INK = lv_color_hex(0x67628C);
// // static const lv_color_t C_AMBER = lv_color_hex(0xF4E9D7);
// // static const lv_color_t C_AMBER_INK = lv_color_hex(0x80613A);
// // static const lv_color_t C_RED = lv_color_hex(0xFCE6E2);
// // static const lv_color_t C_RED_INK = lv_color_hex(0x9B302B);

// static lv_color_t C_BG, C_PANEL, C_TEXT, C_MUTED, C_LINE;
// static const lv_color_t C_ROSE = lv_color_hex(0x7D5267);
// // static const lv_color_t C_ROSE_INK = lv_color_hex(0xFAF8F5);
// static const lv_color_t C_SAGE = lv_color_hex(0x3F6247);
// // static const lv_color_t C_SAGE_INK = lv_color_hex(0xFAF8F5);
// static const lv_color_t C_LILAC = lv_color_hex(0x7D5267);
// // static const lv_color_t C_LILAC_INK = lv_color_hex(0xFAF8F5);
// static const lv_color_t C_AMBER = lv_color_hex(0x9E6720);
// // static const lv_color_t C_AMBER_INK = lv_color_hex(0xFAF8F5);
// static const lv_color_t C_RED = lv_color_hex(0xB84A39);
// // static const lv_color_t C_RED_INK = lv_color_hex(0xFAF8F5);

// static lv_color_t C_ROSE_INK;
// static lv_color_t C_SAGE_INK;
// static lv_color_t C_LILAC_INK;
// static lv_color_t C_AMBER_INK;
// static lv_color_t C_RED_INK;

// static const char *tr(const char *en, const char *nl) { return dutch ? nl : en; }
// static void render();
// // static void record_event(const char *en, const char *nl, const char *detail_en, const char *detail_nl) {
// //   snprintf(latest_event, sizeof(latest_event), "%s", tr(en, nl));
// //   snprintf(latest_detail, sizeof(latest_detail), "%s", tr(detail_en, detail_nl));
// //   snprintf(latest_time, sizeof(latest_time), "%s", tr("Just now", "Zojuist"));
// //   activity_count++;
// // }



// // Activity history
// #define MAX_ACTIVITIES 20

// struct ActivityEntry {
//   char time[20];
//   char event[64];
//   char detail[100];
//   char date[20];
//   int category;
// };

// static ActivityEntry activities[MAX_ACTIVITIES];
// // int activity_count = 0;


// // Add a new activity at the top of the history
// static void add_activity(
//   const char *time,
//   const char *event,
//   const char *detail,
//   const char *date,
//   int category
// ) {
//   // Move older entries down
//   int last = activity_count;
//   if(last >= MAX_ACTIVITIES) {
//     last = MAX_ACTIVITIES - 1;
//   } else {
//     activity_count++;
//   }

//   for(int i = last; i > 0; i--) {
//     activities[i] = activities[i - 1];
//   }

//   // Insert the new entry
//   snprintf(activities[0].time, sizeof(activities[0].time), "%s", time);
//   snprintf(activities[0].event, sizeof(activities[0].event), "%s", event);
//   snprintf(activities[0].detail, sizeof(activities[0].detail), "%s", detail);
//   snprintf(activities[0].date, sizeof(activities[0].date), "%s", date);

//   activities[0].category = category;
// }

// static void record_event(const char *en, const char *nl,
//                          const char *detail_en, const char *detail_nl) {
//   const char *event = tr(en, nl);
//   const char *detail = tr(detail_en, detail_nl);
//   const char *time = tr("Just now", "Zojuist");

//   snprintf(latest_event, sizeof(latest_event), "%s", event);
//   snprintf(latest_detail, sizeof(latest_detail), "%s", detail);
//   snprintf(latest_time, sizeof(latest_time), "%s", time);

//   int category = FILTER_HOME;

//   // Milo-related events belong to the Milo filter
//   if (strstr(en, "Milo") != nullptr ||
//       strstr(en, "walk") != nullptr ||
//       strstr(en, "Breakfast") != nullptr) {
//     category = FILTER_MILO;
//   }

//   add_activity(time, event, detail, "TODAY", category);
// }

// static void init_demo_activity() {
//   if(activity_count > 0) return;

//   // Add oldest first, so newest ends up at the top
//   add_activity(
//     "Yesterday",
//     "Bins emptied",
//     "General waste - Yesterday",
//     "YESTERDAY",
//     FILTER_HOME
//   );

//   add_activity(
//     "7:45 AM",
//     "A good morning walk",
//     "32-minute walk - Leash docking station",
//     "TODAY",
//     FILTER_MILO
//   );

//   add_activity(
//     "8:30 AM",
//     "Breakfast for Milo",
//     "Food bowl refilled - Kitchen",
//     "TODAY",
//     FILTER_MILO
//   );

//   add_activity(
//     "9:00 AM",
//     "Home status updated",
//     "Household activity recorded",
//     "TODAY",
//     FILTER_HOME
//   );
// }


// static void colors() {
//   // if (dark_mode) {
//   //   C_BG = lv_color_hex(0x211F23); C_PANEL = lv_color_hex(0x302C32);
//   //   C_TEXT = lv_color_hex(0xF4EEF1); C_MUTED = lv_color_hex(0xB9AEB7);
//   //   C_LINE = lv_color_hex(0x514750);
//   // } else {
//   //   C_BG = lv_color_hex(0xF8F6F2); C_PANEL = lv_color_hex(0xFFFFFF);
//   //   C_TEXT = lv_color_hex(0x302B30); C_MUTED = lv_color_hex(0x817780);
//   //   C_LINE = lv_color_hex(0xE8E1DA);
//   // }
//   if(dark_mode) {
//     C_BG    = lv_color_hex(0x1E2220);
//     C_PANEL = lv_color_hex(0x292F2B);
//     C_TEXT  = lv_color_hex(0xFAF8F5);
//     C_MUTED = lv_color_hex(0xC2C5BF);
//     C_LINE  = lv_color_hex(0x414943);
//   } else {
//     C_BG    = lv_color_hex(0xFAF8F5);
//     C_PANEL = lv_color_hex(0xFFFFFF);
//     C_TEXT  = lv_color_hex(0x1E2220);
//     C_MUTED = lv_color_hex(0xAAA59E);
//     C_LINE  = lv_color_hex(0xDED9D2);
//   }
//   if(dark_mode) {
//     C_ROSE_INK  = lv_color_hex(0xFAF8F5);
//     C_SAGE_INK  = lv_color_hex(0xFAF8F5);
//     C_LILAC_INK = lv_color_hex(0xFAF8F5);
//     C_AMBER_INK = lv_color_hex(0xFAF8F5);
//     C_RED_INK   = lv_color_hex(0xFAF8F5);
//   } else {
//     C_ROSE_INK  = lv_color_hex(0x1E2220);
//     C_SAGE_INK  = lv_color_hex(0x1E2220);
//     C_LILAC_INK = lv_color_hex(0x1E2220);
//     C_AMBER_INK = lv_color_hex(0x1E2220);
//     C_RED_INK   = lv_color_hex(0x1E2220);
//   }
// }
// static void label(lv_obj_t *p, const char *txt, int x, int y, lv_color_t color, bool bold=false) {
//   lv_obj_t *o = lv_label_create(p); lv_label_set_text(o, txt); lv_obj_set_pos(o, x, y);
//   lv_obj_set_style_text_font(o, &lv_font_montserrat_14, 0);
//   lv_obj_set_style_text_color(o, color, 0);
//   if (bold) lv_obj_set_style_text_font(o, &lv_font_montserrat_14, 0);
//   lv_label_set_long_mode(o, LV_LABEL_LONG_DOT);
// }
// static void button_style(lv_obj_t *b, lv_color_t bg, lv_color_t fg) {
//   lv_obj_set_style_bg_color(b, bg, 0); lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
//   lv_obj_set_style_radius(b, 12, 0); lv_obj_set_style_border_width(b, 0, 0);
//   lv_obj_set_style_text_color(b, fg, 0); lv_obj_set_style_pad_hor(b, 5, 0);
//   lv_obj_set_style_pad_ver(b, 3, 0);
// }
// static void nav_event(lv_event_t *e);
// static void action_event(lv_event_t *e);
// static lv_obj_t *make_button(lv_obj_t *p, const char *txt, int x, int y, int w, int h,
//                              lv_color_t bg, lv_color_t fg, intptr_t id, lv_event_cb_t cb=action_event) {
//   lv_obj_t *b = lv_button_create(p); lv_obj_set_pos(b, x, y); lv_obj_set_size(b, w, h);
//   button_style(b, bg, fg); lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, (void*)id);
//   lv_obj_t *t = lv_label_create(b); lv_label_set_text(t, txt); lv_obj_center(t); return b;
// }
// // static lv_obj_t *make_card(lv_obj_t *p, int x, int y, int w, int h, const char *eyebrow,
// //                            const char *title, const char *status, const char *sub, lv_color_t accent,
// //                            intptr_t id, bool clickable=true) {
// //   lv_obj_t *c = lv_obj_create(p); lv_obj_set_pos(c,x,y); lv_obj_set_size(c,w,h);
// //   // lv_obj_remove_flag(c, LV_OBJ_FLAG_SCROLLABLE);
// //   lv_obj_set_style_bg_color(c,C_PANEL,0); lv_obj_set_style_bg_opa(c,LV_OPA_COVER,0);
// //   lv_obj_set_style_border_color(c,C_LINE,0); lv_obj_set_style_border_width(c,1,0);
// //   lv_obj_set_style_radius(c,17,0); lv_obj_set_style_pad_all(c,4,0);
// //   label(c,eyebrow,0,0,C_MUTED); label(c,title,0,25,C_TEXT,true);
// //   label(c,status,0,54,accent,true); label(c,sub,0,82,C_MUTED);
// //   if (clickable) { lv_obj_add_flag(c,LV_OBJ_FLAG_CLICKABLE); lv_obj_add_event_cb(c,action_event,LV_EVENT_CLICKED,(void*)id); }
// //   return c;
// // }

// static lv_obj_t *make_card(lv_obj_t *p, int x, int y, int w, int h, const char *eyebrow,
//                            const char *title, const char *status, const char *sub,
//                            lv_color_t accent, lv_color_t background,
//                            intptr_t id, bool clickable=true) {
//   lv_obj_t *c = lv_obj_create(p);
//   lv_obj_set_pos(c,x,y);
//   lv_obj_set_size(c,w,h);

//   lv_obj_remove_flag(c, LV_OBJ_FLAG_SCROLLABLE);

//   lv_obj_set_style_bg_color(c,background,0);
//   lv_obj_set_style_bg_opa(c,LV_OPA_COVER,0);
//   lv_obj_set_style_border_color(c,C_LINE,0);
//   lv_obj_set_style_border_width(c,1,0);
//   lv_obj_set_style_radius(c,17,0);
//   lv_obj_set_style_pad_all(c,4,0);

//   label(c,eyebrow,6,8,C_MUTED);
//   label(c,title,6,33,C_TEXT,true);
//   label(c,status,6,62,accent,true);
//   label(c,sub,6,90,C_MUTED);

//   if (clickable) {
//     lv_obj_add_flag(c,LV_OBJ_FLAG_CLICKABLE);
//     lv_obj_add_event_cb(c,action_event,LV_EVENT_CLICKED,(void*)id);
//   }
//   return c;
// }

// static void header(lv_obj_t *root, const char *title) {
//   lv_obj_t *bar=lv_obj_create(root); lv_obj_set_pos(bar,0,0); lv_obj_set_size(bar,800,66);
//   lv_obj_remove_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
//   lv_obj_set_style_bg_color(bar,C_PANEL,0); lv_obj_set_style_bg_opa(bar,LV_OPA_COVER,0);
//   lv_obj_set_style_border_width(bar,0,0); lv_obj_set_style_radius(bar,0,0);
//   label(bar,"Noted.",20,0,C_ROSE_INK,true); label(bar,title,20,16,C_TEXT);
//   make_button(bar,tr("Home","Thuis"),472,-5,86,38,page==PAGE_HOME?C_ROSE:C_BG,C_ROSE_INK,PAGE_HOME,nav_event);
//   make_button(bar,tr("Activity","Activiteit"),564,-5,100,38,page==PAGE_ACTIVITY?C_ROSE:C_BG,C_ROSE_INK,PAGE_ACTIVITY,nav_event);
//   make_button(bar,tr("Settings","Instellingen"),670,-5,98,38,page==PAGE_SETTINGS?C_ROSE:C_BG,C_ROSE_INK,PAGE_SETTINGS,nav_event);
// }
// static void nav_event(lv_event_t *e) { page=(Page)(intptr_t)lv_event_get_user_data(e); render(); }
// static void open_detail(Station s) { detail=s; page=PAGE_DETAIL; render(); }
// static void action_event(lv_event_t *e) {
//   intptr_t id=(intptr_t)lv_event_get_user_data(e);
//   if (id>=100 && id<=103) { open_detail((Station)(id-100)); return; }
//   switch(id) {
//     case 1: mail_collected=true; record_event("Mail collected","Post opgehaald","Manually confirmed - Demo home","Handmatig bevestigd - Demohuis"); break;
//     case 2: bottles_returned=true; record_event("Bottles returned","Flessen ingeleverd","Crate marked as emptied","Krat als geleegd gemarkeerd"); break;
//     case 3: milo_fed=!milo_fed; record_event(milo_fed?"Breakfast for Milo":"Milo feeding reset",milo_fed?"Milo gevoerd":"Voeren van Milo hersteld","Food bowl update","Update voerbak"); break;
//     case 4: milo_walked=!milo_walked; record_event(milo_walked?"A good morning walk":"Milo walk reset",milo_walked?"Milo uitgelaten":"Wandeling van Milo hersteld","Walk manually updated","Wandeling handmatig bijgewerkt"); break;
//     case 5: gft_outside=!gft_outside; record_event(gft_outside?"GFT put outside":"GFT returned to its spot",gft_outside?"GFT buiten gezet":"GFT teruggezet","Container position changed","Containerpositie gewijzigd"); break;
//     case 6: dutch=!dutch; break;
//     case 7: dark_mode=!dark_mode; break;
//     case 8: notifications=!notifications; break;
//     case 9: text_scale=(text_scale+1)%3; break;
//     case 10: member_count++; if(member_count>5) member_count=1; break;
//     case 11: station_enabled[ST_MILO]=!station_enabled[ST_MILO]; break;
//     case 12: station_enabled[ST_MAIL]=!station_enabled[ST_MAIL]; break;
//     case 13: station_enabled[ST_BOTTLES]=!station_enabled[ST_BOTTLES]; break;
//     case 14: station_enabled[ST_TRASH]=!station_enabled[ST_TRASH]; break;
//     case 15: gft_shown=!gft_shown; break;
//     case 16: pmd_shown=!pmd_shown; break;
//     case 17: rest_shown=!rest_shown; break;
//     case 18: paper_shown=!paper_shown; break;
//     case 19: activity_filter=FILTER_ALL; page=PAGE_ACTIVITY; break;
//     case 20: activity_filter=FILTER_HOME; page=PAGE_ACTIVITY; break;
//     case 21: activity_filter=FILTER_MILO; page=PAGE_ACTIVITY; break;
//     case 22: mail_collected=false; break;
//     case 23: bottles_returned=false; break;
//     case 24: page=PAGE_HOME; break;
//   }
//   render();
// }

// static void add_battery_indicator(lv_obj_t *card, int battery, int x) {
//   lv_color_t battery_color;

//   if (battery > 50)
//     battery_color = C_SAGE_INK;
//   else if (battery >= 20)
//     battery_color = C_AMBER_INK;
//   else
//     battery_color = C_RED_INK;

//   char text[16];
//   snprintf(text, sizeof(text), "%d%%", battery);

//   label(card, text, x, 5, battery_color, true);
// }
// static void render_home(lv_obj_t *root) {
//   header(root,tr("A little closer to home.","Een beetje dichter bij thuis."));
//   label(root,tr("Your home, in the loop","Thuis, op de hoogte"),40,82,C_TEXT,true);
//   char greeting[100]; snprintf(greeting,sizeof(greeting),"%s",tr("Your home's little updates, all in one place.","Alle kleine updates van thuis op één plek."));
//   label(root,greeting,40,107,C_MUTED);
//   int attention=(!mail_collected&&station_enabled[ST_MAIL])+(!bottles_returned&&station_enabled[ST_BOTTLES]);
//   char summary[120]; snprintf(summary,sizeof(summary),"%s",attention?tr("A couple of little things need attention","Een paar dingen vragen aandacht"):tr("Everything's taken care of. Enjoy a little peace of mind.","Alles is geregeld. Geniet van de rust."));
//   lv_obj_t *banner=lv_obj_create(root); lv_obj_set_pos(banner,24,132); lv_obj_set_size(banner,752,48);
//   lv_obj_remove_flag(banner, LV_OBJ_FLAG_SCROLLABLE);
//   lv_obj_set_style_bg_color(banner,C_ROSE,0); lv_obj_set_style_bg_opa(banner,LV_OPA_COVER,0); lv_obj_set_style_radius(banner,13,0); lv_obj_set_style_border_width(banner,0,0);
//   label(banner,summary,14,-4,C_ROSE_INK,true);
//   // if(station_enabled[ST_MILO]) make_card(root,24,192,362,112,tr("MILO'S DAY","MILO'S DAG"),tr("Happy dog, happy home","Blije hond, fijn thuis"),milo_fed&&milo_walked?tr("Fed & walked","Gevoerd & uitgelaten"):tr("Needs a little care","Heeft wat aandacht nodig"),tr("Food bowl and leash docking stations","Dockingstations bij voerbak en riem"),C_AMBER_INK,100+ST_MILO);
//   if(station_enabled[ST_MILO]) {
//     lv_obj_t *milo_card = make_card(root,24,192,362,130,
//     tr("MILO'S DAY","MILO'S DAG"),
//     tr("Happy dog, happy home","Blije hond, fijn thuis"),
//     milo_fed&&milo_walked
//       ?tr("Fed & walked","Gevoerd & uitgelaten")
//       :tr("Needs a little care","Heeft wat aandacht nodig"),
//     tr("Food bowl and leash docking stations","Dockingstations bij voerbak en riem"),
//     milo_fed&&milo_walked?C_SAGE_INK:C_AMBER_INK,
//     milo_fed&&milo_walked?C_SAGE:C_AMBER,
//     100+ST_MILO);
//     add_battery_indicator(milo_card, station_battery[ST_MILO], 310);
//   }
//   if(station_enabled[ST_MAIL]) {
//     lv_obj_t *mail_card = make_card(root,402,192,374,130,
//     tr("MAILBOX","BRIEVENBUS"),
//     tr("A little something for you","Er ligt iets voor je klaar"),
//     mail_collected?tr("All collected","Alles opgehaald"):tr("You've got mail","Je hebt post"),
//     mail_collected?tr("Nothing waiting outside","Er ligt geen post meer"):tr("Arrived at 10:42 AM","Bezorgd om 10:42"),
//     mail_collected?C_SAGE_INK:C_AMBER_INK,
//     mail_collected?C_SAGE:C_AMBER,
//     100+ST_MAIL);
//     add_battery_indicator(mail_card, station_battery[ST_MAIL], 322);
//   }
//   // if(station_enabled[ST_MAIL]) {
//   //   make_card(root,402,192,374,112,tr("MAILBOX","BRIEVENBUS"),tr("A little something for you","Er ligt iets voor je klaar"),mail_collected?tr("All collected","Alles opgehaald"):tr("You've got mail","Je hebt post"),mail_collected?tr("Nothing waiting outside","Er ligt geen post meer"):tr("Arrived at 10:42 AM","Bezorgd om 10:42"),C_LILAC_INK,100+ST_MAIL);
//   //   make_button(root,mail_collected?tr("Reset demo","Demo herstellen"):tr("Mark collected","Markeer opgehaald"),624,265,137,29,C_LILAC,C_LILAC_INK,mail_collected?22:1);
//   // }

//   if(station_enabled[ST_BOTTLES]) {
//     lv_obj_t *bottles_card = make_card(root,24,335,362,130,
//       tr("BOTTLE CRATE","STATIEGELDKRAT"),
//       tr("Little returns add up","Alle beetjes helpen"),
//       bottles_returned?tr("Plenty of space","Genoeg ruimte"):tr("Almost full - 80%","Bijna vol - 80%"),
//       bottles_returned?tr("Crate is empty","Het krat is leeg"):tr("Time for a return trip soon","Binnenkort even inleveren"),
//       bottles_returned?C_SAGE_INK:C_AMBER_INK,
//     bottles_returned?C_SAGE:C_AMBER,
//     100+ST_BOTTLES);
//     add_battery_indicator(bottles_card, station_battery[ST_BOTTLES], 310);
//   }
//   // if(station_enabled[ST_BOTTLES]) {
//   //   make_card(root,24,318,362,112,tr("BOTTLE CRATE","STATIEGELDKRAT"),tr("Little returns add up","Alle beetjes helpen"),bottles_returned?tr("Plenty of space","Genoeg ruimte"):tr("Almost full - 80%","Bijna vol - 80%"),bottles_returned?tr("Crate is empty","Het krat is leeg"):tr("Time for a return trip soon","Binnenkort even inleveren"),C_SAGE_INK,100+ST_BOTTLES);
//   //   make_button(root,bottles_returned?tr("Reset demo","Demo herstellen"):tr("Mark returned","Markeer ingeleverd"),232,390,140,29,C_SAGE,C_SAGE_INK,bottles_returned?23:2);
//   // }

//   if(station_enabled[ST_TRASH]) {
//     lv_color_t trash_bg;
//     lv_color_t trash_ink;
//     const char *trash_status;
//     const char *trash_detail;

//     if(days_until_collection < 0) {
//       trash_bg = C_RED;
//       trash_ink = C_RED_INK;
//       trash_status = tr("Collection overdue","Inzameling verlopen");
//       trash_detail = tr("The bin still needs collecting","De container moet nog geleegd worden");
//     }
//     else if(days_until_collection <= 2) {
//       trash_bg = C_AMBER;
//       trash_ink = C_AMBER_INK;
//       trash_status = tr("Collection approaching","Inzameling binnenkort");
//       trash_detail = tr("Prepare your bin","Zet je container klaar");
//     }
//     else {
//       trash_bg = C_SAGE;
//       trash_ink = C_SAGE_INK;
//       trash_status = tr("All looking good","Alles in orde");
//       trash_detail = tr("Next collection in 6 days","Volgende inzameling over 6 dagen");
//     }

//     lv_obj_t *trash_card = make_card(root,402,335,374,130,
//       tr("TRASH CONTAINERS","AFVALCONTAINERS"),
//       tr("A fresh start outside","Buiten weer opgeruimd"),
//       trash_status,
//       trash_detail,
//       trash_ink,
//       trash_bg,
//       100+ST_TRASH);
//     add_battery_indicator(trash_card, station_battery[ST_TRASH], 322);
//   }
//   // if(station_enabled[ST_TRASH]) make_card(root,402,318,374,112,tr("TRASH CONTAINERS","AFVALCONTAINERS"),tr("A fresh start outside","Buiten weer opgeruimd"),tr("Emptied yesterday","Gisteren geleegd"),tr("Next collection in 6 days","Volgende inzameling over 6 dagen"),C_AMBER_INK,100+ST_TRASH);
// }
// static void render_detail(lv_obj_t *root) {
//   const char *title=""; const char *subtitle=""; const char *status=""; const char *reading=""; const char *desc=""; lv_color_t accent=C_SAGE_INK;
//   if(detail==ST_MILO){title=tr("Milo's day","Milo's dag");subtitle=tr("Happy dog, happy home","Blije hond, fijn thuis");status=(milo_fed&&milo_walked)?tr("All taken care of","Helemaal verzorgd"):tr("Needs a little care","Heeft wat aandacht nodig");reading=tr("Fed at 8:30 AM · Walked at 7:45 AM","Gevoerd om 08:30 · Uitgelaten om 07:45");desc=tr("Milo's food bowl and leash docking stations keep you in the loop. His last walk was 32 minutes.","De dockingstations bij Milo's voerbak en riem houden je op de hoogte. Zijn laatste wandeling duurde 32 minuten.");accent=C_AMBER_INK;}
//   if(detail==ST_MAIL){title=tr("Mailbox","Brievenbus");subtitle=tr("A little something for you","Er ligt iets voor je klaar");status=mail_collected?tr("Mailbox is empty","De brievenbus is leeg"):tr("Ready to collect","Klaar om op te halen");reading=mail_collected?tr("Nothing waiting outside","Er ligt geen post meer"):tr("Arrived at 10:42 AM","Bezorgd om 10:42");desc=tr("The mailbox docking station detected a delivery. Take a look when you head outside.","Het dockingstation bij de brievenbus heeft post gedetecteerd. Kijk even als je naar buiten gaat.");accent=C_LILAC_INK;}
//   if(detail==ST_BOTTLES){title=tr("Bottle crate","Statiegeldkrat");subtitle=tr("Little returns add up","Alle beetjes helpen");status=bottles_returned?tr("Plenty of space","Genoeg ruimte"):tr("Almost full · 80%","Bijna vol · 80%");reading=bottles_returned?tr("Crate is empty","Het krat is leeg"):tr("Time for a return trip soon","Binnenkort even inleveren");desc=tr("The crate's fill sensor estimates how much space is left for your deposit bottles.","Het dockingstation in het krat schat hoeveel ruimte er nog is voor je statiegeldflessen.");accent=C_SAGE_INK;}
//   if(detail==ST_TRASH){title=tr("Trash containers","Afvalcontainers");subtitle=tr("A fresh start outside","Buiten weer opgeruimd");status=tr("Emptied yesterday","Gisteren geleegd");reading=tr("Next collection in 6 days","Volgende inzameling over 6 dagen");desc=tr("Pickup and bin position are simulated. No calendar is connected.","Inzameling en containerpositie zijn gesimuleerd. Er is geen kalender gekoppeld.");accent=C_AMBER_INK;}
//   header(root,title); make_button(root,tr("‹ Back to overview","‹ Terug naar overzicht"),24,78,190,36,C_ROSE,C_ROSE_INK,24);
//   lv_obj_t *panel=lv_obj_create(root); lv_obj_set_pos(panel,24,128); lv_obj_set_size(panel,752,174); lv_obj_set_style_bg_color(panel,C_PANEL,0); lv_obj_set_style_bg_opa(panel,LV_OPA_COVER,0); lv_obj_set_style_border_color(panel,C_LINE,0); lv_obj_set_style_border_width(panel,1,0); lv_obj_set_style_radius(panel,18,0);
//   lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
//   label(panel,title,18,15,C_TEXT,true); label(panel,subtitle,18,42,C_MUTED); label(panel,status,18,76,accent,true); label(panel,reading,18,103,C_TEXT); label(panel,desc,18,132,C_MUTED);
//   if(detail==ST_MILO){make_button(root,milo_fed?tr("Undo feeding","Voeren ongedaan"):tr("Fed Milo","Milo gevoerd"),24,322,170,42,C_AMBER,C_AMBER_INK,3);make_button(root,milo_walked?tr("Undo walk","Wandeling ongedaan"):tr("Walked Milo","Milo uitgelaten"),205,322,170,42,C_AMBER,C_AMBER_INK,4);}
//   if(detail==ST_MAIL) make_button(root,mail_collected?tr("Reset demo","Demo herstellen"):tr("Mark mail as collected","Markeer post als opgehaald"),24,322,250,42,C_LILAC,C_LILAC_INK,mail_collected?22:1);
//   if(detail==ST_BOTTLES) make_button(root,bottles_returned?tr("Reset demo","Demo herstellen"):tr("Mark bottles as returned","Markeer flessen als ingeleverd"),24,322,270,42,C_SAGE,C_SAGE_INK,bottles_returned?23:2);
//   if(detail==ST_TRASH){
//     label(root,tr("Bin types & placement","Containertypen en positie"),24,316,C_TEXT,true);
//     char a[24],b[24],c[32],d[24];
//     snprintf(a,sizeof(a),"%s%s",gft_shown?"ON ":"OFF ","GFT");
//     snprintf(b,sizeof(b),"%sPMD",pmd_shown?"ON ":"OFF ");
//     snprintf(c,sizeof(c),"%s%s",rest_shown?"ON ":"OFF ",tr("General waste","Restafval"));
//     snprintf(d,sizeof(d),"%s%s",paper_shown?"ON ":"OFF ",tr("Paper","Papier"));
//     make_button(root,a,24,344,105,38,gft_shown?C_SAGE:C_BG,C_SAGE_INK,15);
//     make_button(root,b,138,344,105,38,pmd_shown?C_SAGE:C_BG,C_SAGE_INK,16);
//     make_button(root,c,252,344,145,38,rest_shown?C_SAGE:C_BG,C_SAGE_INK,17);
//     make_button(root,d,406,344,105,38,paper_shown?C_SAGE:C_BG,C_SAGE_INK,18);
//     make_button(root,gft_outside?tr("At the curb","Aan de straat"):tr("Still in its spot","Op zijn plek"),24,391,190,36,C_AMBER,C_AMBER_INK,5);
//   }
//   label(root,tr("Simulated docking station · Battery 86% · Connected","Gesimuleerd dockingstation · Batterij 86% · Verbonden"),24,447,C_MUTED);
// }
// // static void render_activity(lv_obj_t *root) {
// //   header(root,tr("The little moments","De kleine momenten"));
// //   label(root,tr("Recent activity","Recente activiteit"),24,83,C_TEXT,true);
// //   make_button(root,tr("All","Alles"),24,112,92,34,activity_filter==FILTER_ALL?C_ROSE:C_PANEL,C_ROSE_INK,19);
// //   make_button(root,tr("Home","Thuis"),124,112,92,34,activity_filter==FILTER_HOME?C_ROSE:C_PANEL,C_ROSE_INK,20);
// //   make_button(root,"Milo",224,112,92,34,activity_filter==FILTER_MILO?C_ROSE:C_PANEL,C_ROSE_INK,21);
// //   const char *times[]={latest_time,"8:30 AM","7:45 AM","Yesterday"};
// //   const char *events[]={latest_event,"Breakfast for Milo","A good morning walk","Bins emptied"};
// //   const char *details[]={latest_detail,"Food bowl refilled · Kitchen","32-minute walk · Leash docking station","General waste · Yesterday"};
// //   int rows=activity_count?4:3;
// //   for(int i=0;i<rows;i++){int idx=activity_count?i:i+1; if(activity_filter==FILTER_MILO && idx==0) continue; if(activity_filter==FILTER_HOME && idx==1) continue;
// //     lv_obj_t *r=lv_obj_create(root);lv_obj_set_pos(r,24,158+i*62);lv_obj_set_size(r,752,52);lv_obj_set_style_bg_color(r,C_PANEL,0);lv_obj_set_style_bg_opa(r,LV_OPA_COVER,0);lv_obj_set_style_border_color(r,C_LINE,0);lv_obj_set_style_border_width(r,1,0);lv_obj_set_style_radius(r,12,0);
// //     lv_obj_remove_flag(r, LV_OBJ_FLAG_SCROLLABLE);
// //     label(r,times[idx],12,7,C_ROSE_INK,true);label(r,events[idx],125,5,C_TEXT,true);label(r,details[idx],125,27,C_MUTED);
// //   }
// //   label(root,tr("Sample activity · Not connected to live sensors","Voorbeeldactiviteit · Niet verbonden met echte dockingstations"),24,438,C_MUTED);
// // }

// // static void render_activity(lv_obj_t *root) {
// //   header(root,tr("The little moments","De kleine momenten"));

// //   // Page title
// //   label(root,tr("Activity journal","Activiteitenlogboek"),24,80,C_TEXT,true);
// //   label(root,tr("A little record of what has been happening.","Een overzicht van wat er thuis gebeurt."),24,103,C_MUTED);

// //   // Summary panels
// //   lv_obj_t *today_card = lv_obj_create(root);
// //   lv_obj_set_pos(today_card,24,132);
// //   lv_obj_set_size(today_card,362,52);
// //   lv_obj_remove_flag(today_card,LV_OBJ_FLAG_SCROLLABLE);
// //   lv_obj_set_style_bg_color(today_card,C_ROSE,0);
// //   lv_obj_set_style_bg_opa(today_card,LV_OPA_COVER,0);
// //   lv_obj_set_style_border_width(today_card,0,0);
// //   lv_obj_set_style_radius(today_card,12,0);

// //   label(today_card,tr("TODAY'S ACTIVITY","ACTIVITEIT VANDAAG"),12,-10,C_ROSE_INK,true);
// //   label(today_card,activity_count ? "4 entries" : "3 entries",12,10,C_ROSE_INK,true);

// //   lv_obj_t *latest_card = lv_obj_create(root);
// //   lv_obj_set_pos(latest_card,402,132);
// //   lv_obj_set_size(latest_card,374,52);
// //   lv_obj_remove_flag(latest_card,LV_OBJ_FLAG_SCROLLABLE);
// //   lv_obj_set_style_bg_color(latest_card,C_PANEL,0);
// //   lv_obj_set_style_bg_opa(latest_card,LV_OPA_COVER,0);
// //   lv_obj_set_style_border_color(latest_card,C_LINE,0);
// //   lv_obj_set_style_border_width(latest_card,1,0);
// //   lv_obj_set_style_radius(latest_card,12,0);

// //   label(latest_card,tr("LATEST UPDATE","LAATSTE UPDATE"),12,-10,C_MUTED,true);
// //   label(latest_card,latest_time,12,10,C_TEXT,true);

// //   // Filters
// //   make_button(root,tr("All","Alles"),24,195,92,32,
// //     activity_filter==FILTER_ALL?C_ROSE:C_PANEL,C_ROSE_INK,19);

// //   make_button(root,tr("Home","Thuis"),124,195,92,32,
// //     activity_filter==FILTER_HOME?C_ROSE:C_PANEL,C_ROSE_INK,20);

// //   make_button(root,"Milo",224,195,92,32,
// //     activity_filter==FILTER_MILO?C_ROSE:C_PANEL,C_ROSE_INK,21);

// //   label(root,tr("RECENT ENTRIES","RECENTE GEBEURTENISSEN"),24,235,C_MUTED,true);

// //   lv_obj_t *activity_list = lv_obj_create(root);
// //   lv_obj_set_pos(activity_list,24,255);
// //   lv_obj_set_size(activity_list,752,180);

// //   lv_obj_set_style_bg_opa(activity_list,LV_OPA_TRANSP,0);
// //   lv_obj_set_style_border_width(activity_list,0,0);
// //   lv_obj_set_style_pad_all(activity_list,0,0);

// //   lv_obj_set_scroll_dir(activity_list,LV_DIR_VER);
// //   lv_obj_set_scrollbar_mode(activity_list,LV_SCROLLBAR_MODE_AUTO);

// //   // Activity data, newest first
// //   const char *times[] = {
// //     latest_time,
// //     "8:30 AM",
// //     "7:45 AM",
// //     "Yesterday"
// //   };

// //   const char *events[] = {
// //     latest_event,
// //     "Breakfast for Milo",
// //     "A good morning walk",
// //     "Bins emptied"
// //   };

// //   const char *details[] = {
// //     latest_detail,
// //     "Food bowl refilled - Kitchen",
// //     "32-minute walk - Leash docking station",
// //     "General waste - Yesterday"
// //   };

// //   const int categories[] = {
// //     FILTER_HOME,
// //     FILTER_MILO,
// //     FILTER_MILO,
// //     FILTER_HOME
// //   };

// //   const char *event_dates[] = {
// //     "TODAY",
// //     "TODAY",
// //     "TODAY",
// //     "YESTERDAY"
// //   };

// //   int visible_count = 0;

// //   for(int i=0;i<4;i++) {

// //     // Apply selected filter
// //     if(activity_filter!=FILTER_ALL &&
// //        activity_filter!=categories[i]) {
// //       continue;
// //     }

// //     // int y = 257 + visible_count*46;

// //     // lv_obj_t *r = lv_obj_create(root);
// //     // lv_obj_set_pos(r,24,y);
// //     lv_obj_t *r = lv_obj_create(activity_list);
// //     lv_obj_set_pos(r,0,visible_count*64);
// //     lv_obj_set_size(r,752,60);

// //     lv_obj_remove_flag(r,LV_OBJ_FLAG_SCROLLABLE);

// //     lv_obj_set_style_bg_color(r,C_PANEL,0);
// //     lv_obj_set_style_bg_opa(r,LV_OPA_COVER,0);
// //     lv_obj_set_style_border_color(r,C_LINE,0);
// //     lv_obj_set_style_border_width(r,1,0);
// //     lv_obj_set_style_radius(r,10,0);

// //     // Time / date
// //     label(r,times[i],12,-5,C_ROSE_INK,true);
// //     label(r,event_dates[i],12,14,C_MUTED);

// //     // Event information
// //     label(r,events[i],125,-6,C_TEXT,true);
// //     label(r,details[i],125,13,C_MUTED);

// //     visible_count++;
// //   }

// //   if(visible_count==0) {
// //     label(root,tr("No activity to show yet.","Nog geen activiteit om weer te geven."),24,270,C_MUTED);
// //   }

// //   // Footer
// //   label(root,tr("Demo activity - Not connected to live sensors","Demoactiviteit - Niet verbonden met echte sensoren"),24,454,C_MUTED);
// // }


// static void render_activity(lv_obj_t *root) {
//   header(root,tr("The little moments","De kleine momenten"));

//   // Page title
//   label(root,tr("Activity journal","Activiteitenlogboek"),24,80,C_TEXT,true);
//   label(root,tr("A little record of what has been happening.","Een overzicht van wat er thuis gebeurt."),24,103,C_MUTED);

//   // Summary panels
//   lv_obj_t *today_card = lv_obj_create(root);
//   lv_obj_set_pos(today_card,24,132);
//   lv_obj_set_size(today_card,362,52);
//   lv_obj_remove_flag(today_card,LV_OBJ_FLAG_SCROLLABLE);
//   lv_obj_set_style_bg_color(today_card,C_ROSE,0);
//   lv_obj_set_style_bg_opa(today_card,LV_OPA_COVER,0);
//   lv_obj_set_style_border_width(today_card,0,0);
//   lv_obj_set_style_radius(today_card,12,0);

//   char count_text[32];
//   snprintf(count_text,sizeof(count_text),"%d entries",activity_count);

//   label(today_card,tr("TODAY'S ACTIVITY","ACTIVITEIT VANDAAG"),12,-10,C_ROSE_INK,true);
//   label(today_card,count_text,12,10,C_ROSE_INK,true);

//   lv_obj_t *latest_card = lv_obj_create(root);
//   lv_obj_set_pos(latest_card,402,132);
//   lv_obj_set_size(latest_card,374,52);
//   lv_obj_remove_flag(latest_card,LV_OBJ_FLAG_SCROLLABLE);
//   lv_obj_set_style_bg_color(latest_card,C_PANEL,0);
//   lv_obj_set_style_bg_opa(latest_card,LV_OPA_COVER,0);
//   lv_obj_set_style_border_color(latest_card,C_LINE,0);
//   lv_obj_set_style_border_width(latest_card,1,0);
//   lv_obj_set_style_radius(latest_card,12,0);

//   label(latest_card,tr("LATEST UPDATE","LAATSTE UPDATE"),12,-10,C_MUTED,true);

//   if(activity_count > 0) {
//     label(latest_card,activities[0].time,12,10,C_TEXT,true);
//   }

//   // Filters
//   make_button(root,tr("All","Alles"),24,195,92,32,
//     activity_filter==FILTER_ALL?C_ROSE:C_PANEL,C_ROSE_INK,19);

//   make_button(root,tr("Home","Thuis"),124,195,92,32,
//     activity_filter==FILTER_HOME?C_ROSE:C_PANEL,C_ROSE_INK,20);

//   make_button(root,"Milo",224,195,92,32,
//     activity_filter==FILTER_MILO?C_ROSE:C_PANEL,C_ROSE_INK,21);

//   label(root,tr("RECENT ENTRIES","RECENTE GEBEURTENISSEN"),24,235,C_MUTED,true);

//   // Scrollable activity list
//   lv_obj_t *activity_list = lv_obj_create(root);
//   lv_obj_set_pos(activity_list,24,255);
//   lv_obj_set_size(activity_list,752,180);

//   lv_obj_set_style_bg_opa(activity_list,LV_OPA_TRANSP,0);
//   lv_obj_set_style_border_width(activity_list,0,0);
//   lv_obj_set_style_pad_all(activity_list,0,0);

//   lv_obj_add_flag(activity_list,LV_OBJ_FLAG_SCROLLABLE);
//   lv_obj_set_scroll_dir(activity_list,LV_DIR_VER);
//   lv_obj_set_scrollbar_mode(activity_list,LV_SCROLLBAR_MODE_AUTO);

//   int visible_count = 0;

//   // Display newest activity first
//   for(int i = 0; i < activity_count; i++) {

//     // Apply selected filter
//     if(activity_filter != FILTER_ALL &&
//        activity_filter != activities[i].category) {
//       continue;
//     }

//     lv_obj_t *r = lv_obj_create(activity_list);
//     lv_obj_set_pos(r,0,visible_count*64);
//     lv_obj_set_size(r,752,60);

//     lv_obj_remove_flag(r,LV_OBJ_FLAG_SCROLLABLE);

//     lv_obj_set_style_bg_color(r,C_PANEL,0);
//     lv_obj_set_style_bg_opa(r,LV_OPA_COVER,0);
//     lv_obj_set_style_border_color(r,C_LINE,0);
//     lv_obj_set_style_border_width(r,1,0);
//     lv_obj_set_style_radius(r,10,0);

//     // Time / date
//     label(r,activities[i].time,12,-5,C_ROSE_INK,true);
//     label(r,activities[i].date,12,14,C_MUTED);

//     // Event information
//     label(r,activities[i].event,125,-6,C_TEXT,true);
//     label(r,activities[i].detail,125,13,C_MUTED);

//     visible_count++;
//   }

//   if(visible_count == 0) {
//     label(root,tr("No activity to show yet.","Nog geen activiteit om weer te geven."),24,270,C_MUTED);
//   }

//   // Footer
//   label(root,tr("Demo activity - Not connected to live sensors","Demoactiviteit - Niet verbonden met echte sensoren"),24,454,C_MUTED);
// }




// static void setting_row(lv_obj_t *root,int y,const char *name,const char *value,int id,lv_color_t tint=C_ROSE){
//   lv_obj_t *r=lv_obj_create(root);lv_obj_set_pos(r,24,y);lv_obj_set_size(r,752,58);lv_obj_set_style_bg_color(r,C_PANEL,0);lv_obj_set_style_bg_opa(r,LV_OPA_COVER,0);lv_obj_set_style_border_color(r,C_LINE,0);lv_obj_set_style_border_width(r,1,0);lv_obj_set_style_radius(r,10,0);
//   lv_obj_remove_flag(r, LV_OBJ_FLAG_SCROLLABLE);
//   label(r,name,12,1,C_TEXT,true);make_button(r,value,535,-10,180,32,tint,C_ROSE_INK,id);
// }
// // static void render_settings(lv_obj_t *root) {
// //   // header(root,tr("Make yourself at home.","Voel je thuis."));
// //   // label(root,tr("Settings","Instellingen"),24,80,C_TEXT,true);
// //   header(root,tr("Make yourself at home.","Voel je thuis."));

// //   lv_obj_t *content = lv_obj_create(root);
// //   lv_obj_set_pos(content,0,72);
// //   lv_obj_set_size(content,800,408);
// //   lv_obj_set_style_bg_opa(content,LV_OPA_TRANSP,0);
// //   lv_obj_set_style_border_width(content,0,0);
// //   lv_obj_set_style_pad_all(content,0,0);
// //   lv_obj_set_scroll_dir(content,LV_DIR_VER);
// //   lv_obj_set_scrollbar_mode(content,LV_SCROLLBAR_MODE_AUTO);
// //   lv_obj_add_flag(content, LV_OBJ_FLAG_SCROLLABLE);
// //   lv_obj_set_scroll_dir(content, LV_DIR_VER);
// //   lv_obj_set_scrollbar_mode(content, LV_SCROLLBAR_MODE_AUTO);
// //   lv_obj_set_scroll_snap_y(content, LV_SCROLL_SNAP_NONE);

// //   label(content,tr("Settings","Instellingen"),24,0,C_TEXT,true);
// //   setting_row(content,30,tr("Language","Taal"),dutch?"Nederlands":"English",6);
// //   setting_row(content,95,tr("Appearance","Weergave"),dark_mode?tr("Dark mode","Donkere modus"):tr("Light mode","Lichte modus"),7);
// //   setting_row(content,160,tr("Text size","Tekstgrootte"),text_scale==0?tr("Standard","Standaard"):text_scale==1?tr("Large","Groot"):tr("Extra large","Extra groot"),9);
// //   setting_row(content,225,tr("In-app alerts","Meldingen in de app"),notifications?tr("Enabled","Ingeschakeld"):tr("Paused","Gepauzeerd"),8);
// //   setting_row(content,290,tr("Household members","Huisgenoten"),member_count==1?"1 member":member_count==2?"2 members":member_count==3?"3 members":member_count==4?"4 members":"5 members",10);
// //   label(root,tr("Connected docking stations · Tap to enable/disable","Verbonden dockingstations · Tik om in/uit te schakelen"),24,359,C_TEXT,true);
// //   char station_labels[4][32];
// //   snprintf(station_labels[0],sizeof(station_labels[0]),"Milo %s",station_enabled[0]?"ON":"OFF");
// //   snprintf(station_labels[1],sizeof(station_labels[1]),"%s %s",tr("Mailbox","Brievenbus"),station_enabled[1]?"ON":"OFF");
// //   snprintf(station_labels[2],sizeof(station_labels[2]),"%s %s",tr("Bottles","Krat"),station_enabled[2]?"ON":"OFF");
// //   snprintf(station_labels[3],sizeof(station_labels[3]),"%s %s",tr("Trash","Afval"),station_enabled[3]?"ON":"OFF");
// //   make_button(root,station_labels[0],24,386,170,34,station_enabled[0]?C_SAGE:C_BG,C_SAGE_INK,11);
// //   make_button(root,station_labels[1],204,386,170,34,station_enabled[1]?C_SAGE:C_BG,C_SAGE_INK,12);
// //   make_button(root,station_labels[2],384,386,170,34,station_enabled[2]?C_SAGE:C_BG,C_SAGE_INK,13);
// //   make_button(root,station_labels[3],564,386,170,34,station_enabled[3]?C_SAGE:C_BG,C_SAGE_INK,14);
// //   label(root,tr("Demo prototype · Sensor data is simulated · Works offline","Demoprototype · Sensordata is gesimuleerd · Werkt offline"),24,445,C_MUTED);
// // }


// static void render_settings(lv_obj_t *root) {
//   header(root,tr("Make yourself at home.","Voel je thuis."));

//   lv_obj_t *content = lv_obj_create(root);
//   lv_obj_set_pos(content,0,66);
//   lv_obj_set_size(content,800,414);

//   lv_obj_set_style_bg_opa(content,LV_OPA_TRANSP,0);
//   lv_obj_set_style_border_width(content,0,0);
//   lv_obj_set_style_pad_all(content,0,0);

//   lv_obj_add_flag(content,LV_OBJ_FLAG_SCROLLABLE);
//   lv_obj_set_scroll_dir(content,LV_DIR_VER);
//   lv_obj_set_scrollbar_mode(content,LV_SCROLLBAR_MODE_AUTO);

//   label(content,tr("Settings","Instellingen"),24,8,C_TEXT,true);

//   setting_row(content,45,tr("Language","Taal"),
//     dutch?"Nederlands":"English",6);

//   setting_row(content,120,tr("Appearance","Weergave"),
//     dark_mode?tr("Dark mode","Donkere modus"):tr("Light mode","Lichte modus"),7);

//   setting_row(content,195,tr("Text size","Tekstgrootte"),
//     text_scale==0?tr("Standard","Standaard"):text_scale==1?tr("Large","Groot"):tr("Extra large","Extra groot"),9);

//   setting_row(content,270,tr("In-app alerts","Meldingen in de app"),
//     notifications?tr("Enabled","Ingeschakeld"):tr("Paused","Gepauzeerd"),8);

//   setting_row(content,345,tr("Household members","Huisgenoten"),
//     member_count==1?"1 member":member_count==2?"2 members":member_count==3?"3 members":member_count==4?"4 members":"5 members",10);

//   label(content,tr("Connected docking stations · Tap to enable/disable",
//     "Verbonden dockingstations · Tik om in/uit te schakelen"),
//     24,425,C_TEXT,true);

//   char station_labels[4][32];

//   snprintf(station_labels[0],sizeof(station_labels[0]),"Milo %s",station_enabled[0]?"ON":"OFF");
//   snprintf(station_labels[1],sizeof(station_labels[1]),"%s %s",tr("Mailbox","Brievenbus"),station_enabled[1]?"ON":"OFF");
//   snprintf(station_labels[2],sizeof(station_labels[2]),"%s %s",tr("Bottles","Krat"),station_enabled[2]?"ON":"OFF");
//   snprintf(station_labels[3],sizeof(station_labels[3]),"%s %s",tr("Trash","Afval"),station_enabled[3]?"ON":"OFF");

//   make_button(content,station_labels[0],24,455,170,38,station_enabled[0]?C_SAGE:C_BG,C_SAGE_INK,11);
//   make_button(content,station_labels[1],204,455,170,38,station_enabled[1]?C_SAGE:C_BG,C_SAGE_INK,12);
//   make_button(content,station_labels[2],384,455,170,38,station_enabled[2]?C_SAGE:C_BG,C_SAGE_INK,13);
//   make_button(content,station_labels[3],564,455,170,38,station_enabled[3]?C_SAGE:C_BG,C_SAGE_INK,14);

//   label(content,tr("Demo prototype · Sensor data is simulated · Works offline",
//     "Demoprototype · Sensordata is gesimuleerd · Werkt offline"),
//     24,510,C_MUTED);
// }


// static void render() {
//   colors(); lv_obj_t *root=lv_screen_active(); lv_obj_clean(root);
//   lv_obj_set_style_bg_color(root,C_BG,0);lv_obj_set_style_bg_opa(root,LV_OPA_COVER,0);
//   if(page==PAGE_HOME) render_home(root); else if(page==PAGE_ACTIVITY) render_activity(root); else if(page==PAGE_SETTINGS) render_settings(root); else render_detail(root);
// }

// void setup(){ 
//   Serial.begin(115200);

//   Serial.println("SETUP STARTED");

//   initWiFi();
//   initESPNow();

//   Serial.println("WIFI INITIALIZATION FINISHED");

//   setup_display(); 
//   render(); 
//   init_demo_activity();
// }

// // void loop(){ loop_display(); Serial.println("ESP32 is running!");}
// void loop() {

//     loop_display();

//     static unsigned long lastPrint = 0;

//     if (millis() - lastPrint >= 1000) {
//         lastPrint = millis();

//         Serial.println("ESP32 is running!");
//     }
// }



#include <Arduino.h>

#include "display.h"
#include "communication/wifi.h"
#include "communication/espnow.h"

void setup() {
    Serial.begin(115200);
    Serial.println("SETUP STARTED");

    initWiFi();
    initESPNow();

    Serial.println("WIFI INITIALIZATION FINISHED");

    display_init();
}

void loop() {
    display_loop();

    static unsigned long lastPrint = 0;
    if (millis() - lastPrint >= 1000) {
        lastPrint = millis();
        Serial.println("ESP32 is running!");
    }
}
