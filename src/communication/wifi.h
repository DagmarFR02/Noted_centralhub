#ifndef WIFI_H
#define WIFI_H

#include <Arduino.h>

// Initialize the Wi-Fi radio for ESP-NOW.
void initWiFi();

// Return the ESP32's MAC address.
String getWiFiMacAddress();

#endif
