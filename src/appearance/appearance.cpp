#include "appearance.h"

static uint8_t current_language = LANGUAGE_ENGLISH;
static bool dark_mode = false;
static uint8_t current_text_size = TEXT_SIZE_STANDARD;

// Theme colours used by display.cpp
lv_color_t C_BG;
lv_color_t C_PANEL;
lv_color_t C_TEXT;
lv_color_t C_MUTED;
lv_color_t C_LINE;

lv_color_t C_ROSE_INK;
lv_color_t C_SAGE_INK;
lv_color_t C_LILAC_INK;
lv_color_t C_AMBER_INK;
lv_color_t C_RED_INK;

// English translations
static const char *english[TXT_COUNT] = {
    "Noted.",
    "Home",
    "Activity",
    "Settings",
    "A little closer to home.",
    "Your home, in the loop",
    "Your home's little updates, all in one place.",
    "A couple of little things need attention",
    "Everything's taken care of. Enjoy a little peace of mind.",
    "MILO'S DAY",
    "Happy dog, happy home",
    "Fed & walked",
    "Needs a little care",
    "Food bowl and leash docking stations",
    "MAILBOX",
    "A little something for you",
    "All collected",
    "You've got mail",
    "Nothing waiting outside",
    "Arrived at 10:42 AM",
    "BOTTLE CRATE",
    "Little returns add up",
    "Plenty of space",
    "Almost full - 80%",
    "Crate is empty",
    "Time for a return trip soon",
    "TRASH CONTAINERS",
    "Collection overdue",
    "The bin still needs collecting",
    "Collection approaching",
    "Prepare your bin",
    "All looking good",
    "Next collection in 6 days",
    "All taken care of",
    "Fed at 8:30 AM · Walked at 7:45 AM",
    "Milo's food bowl and leash docking stations keep you in the loop. His last walk was 32 minutes.",
    "Mailbox is empty",
    "Ready to collect",
    "The mailbox docking station detected a delivery. Take a look when you head outside.",
    "The crate's fill sensor estimates how much space is left for your deposit bottles.",
    "Emptied yesterday",
    "Pickup and bin position are simulated. No calendar is connected.",
    "‹ Back to overview",
    "Undo feeding",
    "Fed Milo",
    "Undo walk",
    "Walked Milo",
    "Reset demo",
    "Mark mail as collected",
    "Mark bottles as returned",
    "Bin types & placement",
    "General waste",
    "Paper",
    "At the curb",
    "Still in its spot",
    "Simulated docking station · Battery 86% · Connected",
    "The little moments",
    "Activity journal",
    "A little record of what has been happening.",
    "TODAY'S ACTIVITY",
    "LATEST UPDATE",
    "All",
    "RECENT ENTRIES",
    "No activity to show yet.",
    "Demo activity - Not connected to live sensors",
    "Wi-Fi connection",
    "‹ Back to settings",
    "Wi-Fi setup interface currently inactive",
    "Network configuration will be handled separately.",
    "Available networks",
    "Scan again",
    "Network scanning is currently disabled.",
    "Make yourself at home.",
    "Language",
    "Appearance",
    "Dark mode",
    "Light mode",
    "Text size",
    "Standard",
    "Large",
    "Extra large",
    "In-app alerts",
    "Enabled",
    "Paused",
    "Household members",
    "Setup interface · Inactive",
    "Add docking stations",
    "Connect new docking stations to your home",
    "Connected docking stations · Tap to enable/disable",
    "Bottles",
    "Trash",
    "Demo prototype · Sensor data is simulated · Works offline",
    "Connect new docking stations to your home.",
    "ESP-NOW communication is currently inactive.",
    "Pairing controls are kept for future use.",
    "Pair station",
    "Continue",
    "Stop sweep",
    "Start channel sweep",
    "Just now",
    "Mail collected",
    "Manually confirmed - Demo home",
    "Bottles returned",
    "Crate marked as emptied",
    "Breakfast for Milo",
    "Milo feeding reset",
    "Food bowl update",
    "A good morning walk",
    "Milo walk reset",
    "Walk manually updated",
    "GFT put outside",
    "GFT returned to its spot",
    "Container position changed",
    "A fresh start outside",
};

// Dutch translations
static const char *dutch[TXT_COUNT] = {
    "Noted.",
    "Thuis",
    "Activiteit",
    "Instellingen",
    "Een beetje dichter bij thuis.",
    "Thuis, op de hoogte",
    "Alle kleine updates van thuis op één plek.",
    "Een paar dingen vragen aandacht",
    "Alles is geregeld. Geniet van de rust.",
    "MILO'S DAG",
    "Blije hond, fijn thuis",
    "Gevoerd & uitgelaten",
    "Heeft wat aandacht nodig",
    "Dockingstations bij voerbak en riem",
    "BRIEVENBUS",
    "Er ligt iets voor je klaar",
    "Alles opgehaald",
    "Je hebt post",
    "Er ligt geen post meer",
    "Bezorgd om 10:42",
    "STATIEGELDKRAT",
    "Alle beetjes helpen",
    "Genoeg ruimte",
    "Bijna vol - 80%",
    "Het krat is leeg",
    "Binnenkort even inleveren",
    "AFVALCONTAINERS",
    "Inzameling verlopen",
    "De container moet nog geleegd worden",
    "Inzameling binnenkort",
    "Zet je container klaar",
    "Alles in orde",
    "Volgende inzameling over 6 dagen",
    "Helemaal verzorgd",
    "Gevoerd om 08:30 · Uitgelaten om 07:45",
    "De dockingstations bij Milo's voerbak en riem houden je op de hoogte. Zijn laatste wandeling duurde 32 minuten.",
    "De brievenbus is leeg",
    "Klaar om op te halen",
    "Het dockingstation bij de brievenbus heeft post gedetecteerd. Kijk even als je naar buiten gaat.",
    "Het dockingstation in het krat schat hoeveel ruimte er nog is voor je statiegeldflessen.",
    "Gisteren geleegd",
    "Inzameling en containerpositie zijn gesimuleerd. Er is geen kalender gekoppeld.",
    "‹ Terug naar overzicht",
    "Voeren ongedaan",
    "Milo gevoerd",
    "Wandeling ongedaan",
    "Milo uitgelaten",
    "Demo herstellen",
    "Markeer post als opgehaald",
    "Markeer flessen als ingeleverd",
    "Containertypen en positie",
    "Restafval",
    "Papier",
    "Aan de straat",
    "Op zijn plek",
    "Gesimuleerd dockingstation · Batterij 86% · Verbonden",
    "De kleine momenten",
    "Activiteitenlogboek",
    "Een overzicht van wat er thuis gebeurt.",
    "ACTIVITEIT VANDAAG",
    "LAATSTE UPDATE",
    "Alles",
    "RECENTE GEBEURTENISSEN",
    "Nog geen activiteit om weer te geven.",
    "Demoactiviteit - Niet verbonden met echte sensoren",
    "Wi-Fi-verbinding",
    "‹ Terug naar instellingen",
    "Wi-Fi-installatie momenteel inactief",
    "Netwerkconfiguratie wordt apart geregeld.",
    "Beschikbare netwerken",
    "Opnieuw zoeken",
    "Netwerken zoeken is momenteel uitgeschakeld.",
    "Voel je thuis.",
    "Taal",
    "Weergave",
    "Donkere modus",
    "Lichte modus",
    "Tekstgrootte",
    "Standaard",
    "Groot",
    "Extra groot",
    "Meldingen in de app",
    "Ingeschakeld",
    "Gepauzeerd",
    "Huisgenoten",
    "Installatie-interface · Inactief",
    "Dockingstations toevoegen",
    "Verbind nieuwe dockingstations met je huis",
    "Verbonden dockingstations · Tik om in/uit te schakelen",
    "Krat",
    "Afval",
    "Demoprototype · Sensordata is gesimuleerd · Werkt offline",
    "Verbind nieuwe dockingstations met je huis.",
    "ESP-NOW-communicatie is momenteel inactief.",
    "Koppelbediening blijft beschikbaar voor later.",
    "Station koppelen",
    "Doorgaan",
    "Stop zoeken",
    "Kanaalscan starten",
    "Zojuist",
    "Post opgehaald",
    "Handmatig bevestigd - Demohuis",
    "Flessen ingeleverd",
    "Krat als geleegd gemarkeerd",
    "Milo gevoerd",
    "Voeren van Milo hersteld",
    "Update voerbak",
    "Een fijne ochtendwandeling",
    "Wandeling van Milo hersteld",
    "Wandeling handmatig bijgewerkt",
    "GFT buiten gezet",
    "GFT teruggezet",
    "Containerpositie gewijzigd",
    "Buiten weer opgeruimd",
};

const char *getText(TextId id) {
    if (id < 0 || id >= TXT_COUNT) {
        return "";
    }

    if (current_language == LANGUAGE_DUTCH) {
        return dutch[id];
    }

    return english[id];
}

void setLanguage(uint8_t language) {
    current_language = (language == LANGUAGE_DUTCH)
        ? LANGUAGE_DUTCH
        : LANGUAGE_ENGLISH;
}

bool isDutch() {
    return current_language == LANGUAGE_DUTCH;
}

void setDarkMode(bool enabled) {
    dark_mode = enabled;
}

bool isDarkMode() {
    return dark_mode;
}

void setTextSize(uint8_t size) {
    if (size > TEXT_SIZE_EXTRA_LARGE) {
        size = TEXT_SIZE_STANDARD;
    }

    current_text_size = size;
}

uint8_t getTextSize() {
    return current_text_size;
}

const lv_font_t *getFont(FontRole role) {

    // Standard
    static const lv_font_t *standard[] = {
        &lv_font_montserrat_14, // Small
        &lv_font_montserrat_16, // Body
        &lv_font_montserrat_20, // Subtitle
        &lv_font_montserrat_24, // Title
        &lv_font_montserrat_32  // Display
    };

    // Large
    static const lv_font_t *large[] = {
        &lv_font_montserrat_16,
        &lv_font_montserrat_20,
        &lv_font_montserrat_24,
        &lv_font_montserrat_28,
        &lv_font_montserrat_40
    };

    // Extra large
    static const lv_font_t *extra_large[] = {
        &lv_font_montserrat_20,
        &lv_font_montserrat_24,
        &lv_font_montserrat_28,
        &lv_font_montserrat_32,
        &lv_font_montserrat_48
    };

    if (role >= 5) {
        role = FONT_BODY;
    }

    switch (current_text_size) {
        case TEXT_SIZE_LARGE:
            return large[role];

        case TEXT_SIZE_EXTRA_LARGE:
            return extra_large[role];

        default:
            return standard[role];
    }
}

void updateAppearanceColors() {
    if (dark_mode) {
        C_BG    = lv_color_hex(0x1E2220);
        C_PANEL = lv_color_hex(0x292F2B);
        C_TEXT  = lv_color_hex(0xFAF8F5);
        C_MUTED = lv_color_hex(0xC2C5BF);
        C_LINE  = lv_color_hex(0x414943);

        C_ROSE_INK  = lv_color_hex(0xFAF8F5);
        C_SAGE_INK  = lv_color_hex(0xFAF8F5);
        C_LILAC_INK = lv_color_hex(0xFAF8F5);
        C_AMBER_INK = lv_color_hex(0xFAF8F5);
        C_RED_INK   = lv_color_hex(0xFAF8F5);
    }
    else {
        C_BG    = lv_color_hex(0xFAF8F5);
        C_PANEL = lv_color_hex(0xFFFFFF);
        C_TEXT  = lv_color_hex(0x1E2220);
        C_MUTED = lv_color_hex(0xAAA59E);
        C_LINE  = lv_color_hex(0xDED9D2);

        C_ROSE_INK  = lv_color_hex(0x1E2220);
        C_SAGE_INK  = lv_color_hex(0x1E2220);
        C_LILAC_INK = lv_color_hex(0x1E2220);
        C_AMBER_INK = lv_color_hex(0x1E2220);
        C_RED_INK   = lv_color_hex(0x1E2220);
    }
}

void initAppearance() {
    // Appearance initialization
}