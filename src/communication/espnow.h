#ifndef ESPNOW_H
#define ESPNOW_H

#include <Arduino.h>

// Initialize ESP-NOW.
void initESPNow();

// Discovery
void startDiscovery();
void espnowLoop();

bool isDiscoveryRunning();
uint8_t getDiscoveredCount();
bool getDiscoveredMac(uint8_t index, uint8_t mac[6]);

// Display's own MAC address
void getDisplayMac(uint8_t mac[6]);

void disconnectStations();

#endif