// // #include <Arduino.h>
// // #include <WiFi.h>

// // #include "display.h"
// // #include "communication/wifi.h"
// // #include "communication/espnow.h"

// // // bool channelSweepStarted = false;

// // static bool channelSweepStarted = false;

// // void setup() {
// //     Serial.begin(115200);
// //     Serial.println("SETUP STARTED");

// //     initWiFi();
// //     initESPNow();

// //     Serial.println("WIFI INITIALIZATION FINISHED");

// //     display_init();
// // }

// // // void loop() {
// // //     display_loop();

// // //     if (!channelSweepStarted && WiFi.status() == WL_CONNECTED) {
// // //         Serial.printf("Wi-Fi confirmed connected. Channel: %d\n", WiFi.channel());
// // //         startChannelSweep();
// // //         channelSweepStarted = true;
// // //     }

// // //     serviceChannelSweep();

// // //     static unsigned long lastPrint = 0;
// // //     if (millis() - lastPrint >= 1000) {
// // //         lastPrint = millis();
// // //         Serial.println("ESP32 is running!");
// // //     }
// // // }


// // void loop() {
// //     display_loop();

// //     serviceWiFi();

// //     if (!channelSweepStarted) {
// //         if (WiFi.status() == WL_CONNECTED) {
// //             Serial.printf("Connected to Wi-Fi on channel %d\n", WiFi.channel());

// //             startChannelSweep();
// //             channelSweepStarted = true;
// //         }
// //     }

// //     serviceChannelSweep();

// //     static unsigned long lastPrint = 0;
// //     if (millis() - lastPrint >= 1000) {
// //         lastPrint = millis();
// //         Serial.println("ESP32 is running!");
// //     }
// // }

// #include <Arduino.h>
// #include <WiFi.h>

// #include "display.h"
// #include "communication/wifi.h"
// // #include "communication/espnow.h"

// bool channelSweepStarted = false;


// void setup() {
//     Serial.begin(115200);
//     Serial.println("SETUP STARTED");

//     initWiFi();
//     // initESPNow();

//     display_init();
// }

// // void loop() {
// //     display_loop();

// //     if (!channelSweepStarted) {
// //         if (WiFi.status() == WL_CONNECTED) {
// //             Serial.println("Wi-Fi connected! Starting channel sweep.");

// //             channelSweepStarted = startChannelSweep();
// //         } else {
// //             // Still waiting. Do not start the sweep.
// //             static unsigned long lastWaitingPrint = 0;

// //             if (millis() - lastWaitingPrint >= 2000) {
// //                 lastWaitingPrint = millis();
// //                 Serial.println("Waiting for Wi-Fi connection...");
// //             }
// //         }
// //     }

// //     serviceChannelSweep();
// // }

// // void loop() {
// //     display_loop();

// //     if (!channelSweepStarted && WiFi.status() == WL_CONNECTED) {
// //         Serial.println("Wi-Fi connected! Starting channel sweep.");

// //         startChannelSweep();
// //         channelSweepStarted = true;
// //     }

// //     serviceChannelSweep();
// // }

// void loop() {
//     display_loop();

//     // Wait for Wi-Fi
//     // if (!channelSweepStarted) {
//     //     if (WiFi.status() == WL_CONNECTED) {
//     //         Serial.println();
//     //         Serial.println("================================");
//     //         Serial.println("WI-FI CONNECTED!");
//     //         Serial.printf("Wi-Fi channel: %d\n", WiFi.channel());
//     //         Serial.println("Starting ESP-NOW discovery...");
//     //         Serial.println("================================");

//     //         channelSweepStarted = startChannelSweep();
//     //     }
//     //     else {
//     //         static unsigned long lastWaitingPrint = 0;

//     //         if (millis() - lastWaitingPrint >= 2000) {
//     //             lastWaitingPrint = millis();

//     //             Serial.println("Waiting for Wi-Fi connection...");
//     //             Serial.printf("Wi-Fi status: %d\n", WiFi.status());
//     //         }
//     //     }
//     // }

//     // Service the sweep
//     // serviceChannelSweep();

//     // Original running diagnostic
//     static unsigned long lastPrint = 0;
//     if (millis() - lastPrint >= 1000) {
//         lastPrint = millis();
//         Serial.println("ESP32 is running!");
//     }
// }



#include <Arduino.h>

#include "display.h"
#include "communication/wifi.h"
#include "communication/espnow.h"

void setup() {
    Serial.begin(115200);
    Serial.println("SETUP STARTED");

    // Initialize the Wi-Fi radio in station mode
    // and configure the fixed ESP-NOW channel.
    initWiFi();

    // Initialize ESP-NOW.
    initESPNow();

    // Initialize the display.
    display_init();

    Serial.println("Initialization finished.");
}

void loop() {
    display_loop();
}
