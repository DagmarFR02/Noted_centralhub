#ifndef WIFI_H
#define WIFI_H

#include <Arduino.h>

// Initialize Wi-Fi and print the ESP32 MAC address
void initWiFi();

// Return the ESP32's MAC address
String getWiFiMacAddress();

#endif
