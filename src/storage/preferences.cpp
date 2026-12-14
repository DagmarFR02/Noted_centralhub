#include "preferences.h"

#include <Preferences.h>

static Preferences preferences;

void initPreferences() {
    preferences.begin("homebody", false);
}

bool loadStationEnabled(uint8_t station) {
    char key[12];
    snprintf(key, sizeof(key), "station%u", station);

    return preferences.getBool(key, true);
}

void saveStationEnabled(uint8_t station, bool enabled) {
    char key[12];
    snprintf(key, sizeof(key), "station%u", station);

    preferences.putBool(key, enabled);
}

bool loadDarkMode() {
    return preferences.getBool("darkmode", false);
}

void saveDarkMode(bool enabled) {
    preferences.putBool("darkmode", enabled);
}

uint8_t loadTextSize() {
    return preferences.getUChar("textsize", 0);
}

void saveTextSize(uint8_t textSize) {
    preferences.putUChar("textsize", textSize);
}

uint8_t loadLanguage() {
    return preferences.getUChar("language", 0);
}

void saveLanguage(uint8_t language) {
    preferences.putUChar("language", language);
}