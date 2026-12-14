// // #ifndef WIFI_H
// // #define WIFI_H

// // #include <Arduino.h>

// // // Initialize Wi-Fi and print the ESP32 MAC address
// // void initWiFi();

// // // Return the ESP32's MAC address
// // String getWiFiMacAddress();

// // #endif

// #ifndef WIFI_H
// #define WIFI_H

// #include <Arduino.h>

// struct WiFiNetworkInfo {
//     String ssid;
//     int32_t rssi;
//     bool secured;
// };

// enum WiFiScanState {
//     HUB_WIFI_SCAN_IDLE,
//     HUB_WIFI_SCAN_RUNNING,
//     HUB_WIFI_SCAN_DONE,
//     HUB_WIFI_SCAN_ERROR
// };

// // Start Wi-Fi in station mode and reconnect to saved credentials, if available.
// void initWiFi();

// // Start an asynchronous scan. The display remains responsive while scanning.
// bool startWiFiScan();
// WiFiScanState getWiFiScanState();
// int getWiFiNetworkCount();
// bool getWiFiNetwork(int index, WiFiNetworkInfo &network);

// // Begin a connection attempt. Credentials are saved only after connection succeeds.
// void connectToWiFi(const char *ssid, const char *password);
// void serviceWiFi();

// // Existing helper retained for the serial diagnostics in main.cpp.
// String getWiFiMacAddress();


// bool isWiFiConnected();
// uint8_t getWiFiChannel();
// // void pauseWiFiForSweep();
// bool pauseWiFiForSweep();
// bool isWiFiDisconnectedForSweep();
// void resumeWiFiAfterSweep();

// // Switch between normal Wi-Fi operation and idle-radio mode.
// void setWiFiIdle(bool idle);
// bool isWiFiIdle();

// // Read the radio's current channel, including while disconnected.
// bool getWiFiRadioChannel(uint8_t &channel);

// void pauseChannelSweepForDiscovery();
// bool isChannelSweepPaused();
// void continueChannelSweep();
// bool getPreferredWiFiChannel(uint8_t &channel);

// #endif


#ifndef WIFI_H
#define WIFI_H

#include <Arduino.h>

// Initialize the Wi-Fi radio for ESP-NOW.
void initWiFi();

// Return the ESP32's MAC address.
String getWiFiMacAddress();

#endif
