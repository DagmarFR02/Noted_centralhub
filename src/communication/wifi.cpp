#include "wifi.h"
#include <WiFi.h>

// Initialize Wi-Fi in station mode
void initWiFi() {

    WiFi.mode(WIFI_STA);

    Serial.println();
    Serial.println("Wi-Fi initialized!");

    Serial.print("MAC Address: ");
    Serial.println(getWiFiMacAddress());
}

// Retrieve the ESP32's MAC address
String getWiFiMacAddress() {

    return WiFi.macAddress();
}
