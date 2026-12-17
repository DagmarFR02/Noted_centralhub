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

void saveStationMac(uint8_t station, const uint8_t mac[6]) {
    char key[16];
    snprintf(key, sizeof(key), "mac%u", station);

    preferences.putBytes(key, mac, 6);

    uint8_t count = preferences.getUChar("mac_count", 0);
    if (station >= count) {
        preferences.putUChar("mac_count", station + 1);
    }
}

bool loadStationMac(uint8_t station, uint8_t mac[6]) {
    char key[16];
    snprintf(key, sizeof(key), "mac%u", station);

    if (preferences.getBytesLength(key) != 6) {
        return false;
    }

    preferences.getBytes(key, mac, 6);
    return true;
}

uint8_t loadStationMacCount() {
    return preferences.getUChar("mac_count", 0);
}

void clearStationMac(uint8_t station) {
    char key[16];
    snprintf(key, sizeof(key), "mac%u", station);
    preferences.remove(key);
}

void clearAllStationMacs() {
    uint8_t count = loadStationMacCount();

    for (uint8_t i = 0; i < count; i++) {
        clearStationMac(i);
    }

    preferences.putUChar("mac_count", 0);
}