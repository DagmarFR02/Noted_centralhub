#ifndef PREFERENCES_STORAGE_H
#define PREFERENCES_STORAGE_H

#include <Arduino.h>

void initPreferences();

// Docking stations
bool loadStationEnabled(uint8_t station);
void saveStationEnabled(uint8_t station, bool enabled);

// Appearance
bool loadDarkMode();
void saveDarkMode(bool enabled);

uint8_t loadTextSize();
void saveTextSize(uint8_t textSize);

uint8_t loadLanguage();
void saveLanguage(uint8_t language);

void saveStationMac(uint8_t station, const uint8_t mac[6]);
bool loadStationMac(uint8_t station, uint8_t mac[6]);
uint8_t loadStationMacCount();
void clearAllStationMacs();
void clearStationMac(uint8_t station);

#endif