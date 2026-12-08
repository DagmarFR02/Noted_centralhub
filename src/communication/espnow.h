#ifndef ESPNOW_H
#define ESPNOW_H

#include <Arduino.h>

// Initialize ESP-NOW
void initESPNow();

// Print a received ESP-NOW message
void onDataReceived(const uint8_t *mac, const uint8_t *data, int len);

#endif
