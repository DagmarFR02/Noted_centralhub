#include <Arduino.h>

#include "display.h"
#include "communication/wifi.h"
#include "communication/espnow.h"

void setup() {
    Serial.begin(115200);
    Serial.println("SETUP STARTED");

    initWiFi();
    initESPNow();

    Serial.println("WIFI INITIALIZATION FINISHED");

    display_init();
}

void loop() {
    display_loop();

    static unsigned long lastPrint = 0;
    if (millis() - lastPrint >= 1000) {
        lastPrint = millis();
        Serial.println("ESP32 is running!");
    }
}
