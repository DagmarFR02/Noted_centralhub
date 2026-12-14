// // #ifndef ESPNOW_H
// // #define ESPNOW_H

// // #include <Arduino.h>

// // // Initialize ESP-NOW
// // void initESPNow();

// // // Print a received ESP-NOW message
// // void onDataReceived(const uint8_t *mac, const uint8_t *data, int len);

// // #endif


// #ifndef ESPNOW_H
// #define ESPNOW_H

// #include <Arduino.h>

// void initESPNow();

// void onDataReceived(const uint8_t *mac, const uint8_t *data, int len);

// // Start and service the channel discovery sweep.
// bool startChannelSweep();
// void serviceChannelSweep();

// void clearDiscoveredSenders();

// int getDiscoveredSenderCount();
// bool getDiscoveredSenderMAC(int index, uint8_t mac[6]);

// #endif

#ifndef ESPNOW_H
#define ESPNOW_H

#include <Arduino.h>

// Initialize ESP-NOW.
void initESPNow();

#endif