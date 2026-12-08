
#include "espnow.h"
#include <WiFi.h>
#include <esp_now.h>

// Handle incoming ESP-NOW messages
void onDataReceived(const uint8_t *mac, const uint8_t *data, int len) {

    Serial.println();
    Serial.println("=== ESP-NOW MESSAGE RECEIVED ===");

    Serial.print("Sender MAC: ");

    for (int i = 0; i < 6; i++) {
        Serial.printf("%02X", mac[i]);
        if (i < 5) Serial.print(":");
    }

    Serial.println();

    Serial.print("Message length: ");
    Serial.println(len);

    // Serial.print("Message data: ");

    // for (int i = 0; i < len; i++) {
    //     Serial.print((char)data[i]);
    // }

    Serial.print("Message data: ");

    for (int i = 0; i < len; i++) {
        Serial.print((char)data[i]);
    }

    Serial.println();

    // Print the numerical values
    Serial.print("Decimal values: ");

    for (int i = 0; i < len; i++) {
        Serial.print(data[i]);
        Serial.print(" ");
    }

    Serial.println();

    Serial.println();
    Serial.println("================================");
}

// Initialize ESP-NOW
void initESPNow() {

    Serial.println("Initializing ESP-NOW...");

    if (esp_now_init() != ESP_OK) {
        Serial.println("ESP-NOW initialization failed!");
        return;
    }

    esp_now_register_recv_cb(onDataReceived);

    Serial.println("ESP-NOW initialized successfully!");
}
