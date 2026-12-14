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

#endif