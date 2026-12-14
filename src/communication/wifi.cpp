#include "wifi.h"

#include <WiFi.h>
#include <esp_wifi.h>

// All ESP-NOW devices must use this channel.
static constexpr uint8_t ESPNOW_CHANNEL = 1;

void initWiFi() {
    Serial.println();
    Serial.println("Initializing Wi-Fi radio for ESP-NOW...");

    // Start the radio in station mode, without connecting to a router.
    if (!WiFi.mode(WIFI_STA)) {
        Serial.println("Failed to initialize Wi-Fi station mode!");
        return;
    }

    // Configure the fixed ESP-NOW channel.
    esp_err_t result = esp_wifi_set_channel(
        ESPNOW_CHANNEL,
        WIFI_SECOND_CHAN_NONE
    );

    if (result != ESP_OK) {
        Serial.printf(
            "Failed to set ESP-NOW channel: %s\n",
            esp_err_to_name(result)
        );
        return;
    }

    Serial.println("Wi-Fi radio initialized successfully!");
    Serial.printf("ESP-NOW channel: %u\n", ESPNOW_CHANNEL);
    Serial.print("MAC Address: ");
    Serial.println(getWiFiMacAddress());
}

String getWiFiMacAddress() {
    return WiFi.macAddress();
}
