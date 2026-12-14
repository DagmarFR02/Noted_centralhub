#include <Arduino.h>

#include "display.h"
#include "communication/wifi.h"
#include "communication/espnow.h"
#include "storage/preferences.h"
#include "appearance/appearance.h"

void setup() {
    Serial.begin(115200);
    Serial.println("SETUP STARTED");

    // Initialize the Wi-Fi radio in station mode
    // and configure the fixed ESP-NOW channel.
    initWiFi();

    // Initialize ESP-NOW.
    initESPNow();

    initPreferences();
    initAppearance();
    // Initialize the display.
    display_init();

    Serial.println("Initialization finished.");
}

void loop() {
    display_loop();

    static unsigned long lastPrint = 0;

    if (millis() - lastPrint >= 10000) {
        Serial.println("ESP is running...");
        lastPrint = millis();
    }
}
