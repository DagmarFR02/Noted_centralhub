// // #include "wifi.h"
// // #include <WiFi.h>

// // // Initialize Wi-Fi in station mode
// // void initWiFi() {

// //     WiFi.mode(WIFI_STA);

// //     Serial.println();
// //     Serial.println("Wi-Fi initialized!");

// //     Serial.print("MAC Address: ");
// //     Serial.println(getWiFiMacAddress());
// // }

// // // Retrieve the ESP32's MAC address
// // String getWiFiMacAddress() {

// //     return WiFi.macAddress();
// // }


// #include "wifi.h"

// #include <WiFi.h>
// #include <Preferences.h>
// #include <string.h>
// // #include <esp_wifi.h>
// // #include "espnow.h"

// static Preferences wifiPreferences;
// static bool preferencesOpen = false;
// static bool saveCredentialsWhenConnected = false;
// static char pendingSSID[33] = {0};
// static char pendingPassword[65] = {0};
// static WiFiScanState scanState = HUB_WIFI_SCAN_IDLE;
// static volatile bool sweepDisconnectEvent = false;
// static bool wifiIdle = false;
// static volatile bool sweepPaused = false;
// static volatile bool sweepAdvanceRequested = false;
// static uint8_t preferredWiFiChannel = 0;

// enum ChannelSweepState {
//     SWEEP_INACTIVE,
//     SWEEP_WAITING_FOR_DISCONNECT,
//     SWEEP_RUNNING
// };

// static ChannelSweepState channelSweepState = SWEEP_INACTIVE;

// static const uint8_t SWEEP_FIRST_CHANNEL = 1;
// static const uint8_t SWEEP_LAST_CHANNEL = 13;
// static const unsigned long SWEEP_CHANNEL_DURATION = 2500;

// static uint8_t sweepChannel = SWEEP_FIRST_CHANNEL;
// static unsigned long sweepChannelStartedAt = 0;

// void initWiFi() {
//     WiFi.mode(WIFI_STA);

//     WiFi.onEvent(
//         [](WiFiEvent_t event, WiFiEventInfo_t info) {
//             sweepDisconnectEvent = true;
//         },
//         ARDUINO_EVENT_WIFI_STA_DISCONNECTED
//     );

//     WiFi.setAutoReconnect(true);

//     Serial.println();
//     Serial.println("Wi-Fi initialized!");
//     Serial.print("MAC Address: ");
//     Serial.println(getWiFiMacAddress());

//     preferencesOpen = wifiPreferences.begin("homebody-wifi", false);
//     if (!preferencesOpen) {
//         Serial.println("Could not open Wi-Fi credential storage.");
//         return;
//     }

//     String savedSSID = wifiPreferences.getString("ssid", "");
//     String savedPassword = wifiPreferences.getString("password", "");

//     if (savedSSID.length() > 0) {
//         Serial.print("Connecting to saved Wi-Fi network: ");
//         Serial.println(savedSSID);
//         WiFi.begin(savedSSID.c_str(), savedPassword.c_str());
//     } else {
//         Serial.println("No saved Wi-Fi network. Waiting for setup on the display.");
//     }
// }

// bool startWiFiScan() {

//     if (channelSweepState != SWEEP_INACTIVE) {
//         Serial.println("Wi-Fi scan rejected: channel sweep is running.");
//         return false;
//     }

//     if (wifiIdle) {
//         Serial.println("Wi-Fi scan rejected: radio is in idle mode.");
//         return false;
//     }

//     if (scanState == HUB_WIFI_SCAN_RUNNING) {
//         return false;
//     }

//     WiFi.scanDelete();
//     int result = WiFi.scanNetworks(true, false); // asynchronous, do not show hidden networks
//     Serial.printf("WiFi scan start returned: %d\n", result);
//     if (result == WIFI_SCAN_FAILED) {
//         scanState = HUB_WIFI_SCAN_ERROR;
//         return false;
//     }

//     scanState = HUB_WIFI_SCAN_RUNNING;
//     return true;
// }

// WiFiScanState getWiFiScanState() {
//     if (scanState != HUB_WIFI_SCAN_RUNNING) {
//         return scanState;
//     }

//     int result = WiFi.scanComplete();
//     Serial.printf("WiFi scan complete returned: %d\n", result);
//     if (result == WIFI_SCAN_RUNNING) {
//         return HUB_WIFI_SCAN_RUNNING;
//     }
//     if (result == WIFI_SCAN_FAILED) {
//         scanState = HUB_WIFI_SCAN_ERROR;
//     } else {
//         scanState = HUB_WIFI_SCAN_DONE;
//     }
//     return scanState;
// }

// int getWiFiNetworkCount() {
//     if (getWiFiScanState() != HUB_WIFI_SCAN_DONE) {
//         return 0;
//     }
//     int count = WiFi.scanComplete();
//     return count > 0 ? count : 0;
// }

// bool getWiFiNetwork(int index, WiFiNetworkInfo &network) {
//     if (getWiFiScanState() != HUB_WIFI_SCAN_DONE) {
//         return false;
//     }

//     int count = WiFi.scanComplete();
//     if (index < 0 || index >= count) {
//         return false;
//     }

//     network.ssid = WiFi.SSID(index);
//     network.rssi = WiFi.RSSI(index);
//     network.secured = WiFi.encryptionType(index) != WIFI_AUTH_OPEN;
//     return true;
// }

// void connectToWiFi(const char *ssid, const char *password) {
//     if (ssid == nullptr || ssid[0] == '\0') {
//         return;
//     }

//     snprintf(pendingSSID, sizeof(pendingSSID), "%s", ssid);
//     snprintf(pendingPassword, sizeof(pendingPassword), "%s", password ? password : "");
//     saveCredentialsWhenConnected = true;

//     WiFi.scanDelete();
//     scanState = HUB_WIFI_SCAN_IDLE;
//     WiFi.disconnect(false, false);
//     WiFi.begin(pendingSSID, pendingPassword);
// }

// // void serviceWiFi() {
// //     if (!saveCredentialsWhenConnected || WiFi.status() != WL_CONNECTED) {
// //         return;
// //     }

// //     if (!preferencesOpen) {
// //         preferencesOpen = wifiPreferences.begin("homebody-wifi", false);
// //     }

// //     if (preferencesOpen) {
// //         wifiPreferences.putString("ssid", pendingSSID);
// //         wifiPreferences.putString("password", pendingPassword);
// //         Serial.println("Wi-Fi credentials saved after successful connection.");
// //     }

// //     // Clear the RAM copy of the password once it has been stored.
// //     memset(pendingPassword, 0, sizeof(pendingPassword));
// //     saveCredentialsWhenConnected = false;
// // }

// void serviceWiFi() {

//     // Handle the channel sweep without blocking the display loop.
//     if (channelSweepState == SWEEP_WAITING_FOR_DISCONNECT) {

//         if (WiFi.status() != WL_CONNECTED) {

//             sweepChannel = SWEEP_FIRST_CHANNEL;

//             // esp_err_t result = esp_wifi_set_channel(
//             //     sweepChannel,
//             //     WIFI_SECOND_CHAN_NONE
//             // );

//             // if (result == ESP_OK) {
//             //     channelSweepState = SWEEP_RUNNING;
//             //     sweepChannelStartedAt = millis();

//             //     Serial.println();
//             //     Serial.println("Starting one-pass ESP-NOW channel sweep.");
//             //     Serial.printf("Listening on channel %u\n", sweepChannel);
//             // } else {
//             //     Serial.printf(
//             //         "Could not set initial channel: %s\n",
//             //         esp_err_to_name(result)
//             //     );

//             //     channelSweepState = SWEEP_INACTIVE;
//             //     clearDiscoveredSenders();
//             //     sweepPaused = false;
//             //     sweepAdvanceRequested = false;
//             //     WiFi.setAutoReconnect(true);
//             //     WiFi.reconnect();
//             // }
//         }
//     }

//     else if (channelSweepState == SWEEP_RUNNING) {

//         // if (millis() - sweepChannelStartedAt >= SWEEP_CHANNEL_DURATION) {

//         // Stay on this channel until the user presses Continue.
//         if (sweepPaused) {
//             return;
//         }

//         // Either the channel timer expired or the user acknowledged
//         // a newly discovered sender.
//         if (sweepAdvanceRequested ||
//             millis() - sweepChannelStartedAt >= SWEEP_CHANNEL_DURATION) {

//             sweepAdvanceRequested = false;

//             if (sweepChannel < SWEEP_LAST_CHANNEL) {

//                 // sweepChannel++;

//                 // esp_err_t result = esp_wifi_set_channel(
//                 //     sweepChannel,
//                 //     WIFI_SECOND_CHAN_NONE
//                 // );

//                 // if (result == ESP_OK) {
//                 //     sweepChannelStartedAt = millis();

//                 //     Serial.printf(
//                 //         "Listening on channel %u\n",
//                 //         sweepChannel
//                 //     );
//                 // } else {
//                 //     Serial.printf(
//                 //         "Could not switch channel: %s\n",
//                 //         esp_err_to_name(result)
//                 //     );

//                 //     channelSweepState = SWEEP_INACTIVE;
//                 //     clearDiscoveredSenders();
//                 //     sweepPaused = false;
//                 //     sweepAdvanceRequested = false;
//                 //     Serial.println("Sweep stopped. Reconnecting to Wi-Fi.");
//                 //     WiFi.setAutoReconnect(true);
//                 //     WiFi.reconnect();
//                 // }
//             }

//             else {
//                 // All channels have been visited once.
//                 Serial.println();
//                 Serial.println("Channel sweep complete.");
//                 Serial.println("Returning to normal Wi-Fi mode.");

//                 channelSweepState = SWEEP_INACTIVE;

//                 WiFi.setAutoReconnect(true);
//                 bool result = WiFi.reconnect();

//                 Serial.printf(
//                     "Reconnect request: %s\n",
//                     result ? "accepted" : "failed"
//                 );
//             }
//         }
//     }

//     // Keep the existing credential-saving behavior.
//     if (!saveCredentialsWhenConnected || WiFi.status() != WL_CONNECTED) {
//         return;
//     }

//     if (!preferencesOpen) {
//         preferencesOpen = wifiPreferences.begin("homebody-wifi", false);
//     }

//     if (preferencesOpen) {
//         wifiPreferences.putString("ssid", pendingSSID);
//         wifiPreferences.putString("password", pendingPassword);
//         Serial.println("Wi-Fi credentials saved after successful connection.");
//     }

//     memset(pendingPassword, 0, sizeof(pendingPassword));
//     saveCredentialsWhenConnected = false;
// }

// String getWiFiMacAddress() {
//     return WiFi.macAddress();
// }


// bool isWiFiConnected() {
//     return WiFi.status() == WL_CONNECTED;
// }

// uint8_t getWiFiChannel() {
//     return WiFi.channel();
// }

// // void pauseWiFiForSweep() {
// //     Serial.println("Pausing Wi-Fi for ESP-NOW channel sweep...");

// //     WiFi.setAutoReconnect(false);
// //     WiFi.disconnect(false, false);
// // }

// bool pauseWiFiForSweep() {
//     // Serial.println("Pausing Wi-Fi for ESP-NOW channel sweep...");

//     WiFi.setAutoReconnect(false);

//     // Clear any previous disconnect event.
//     sweepDisconnectEvent = false;

//     bool result = WiFi.disconnect(false, false);

//     if (!result) {
//         Serial.println("Wi-Fi disconnect request failed!");
//         return false;
//     }

//     return true;
// }

// bool isWiFiDisconnectedForSweep() {
//     return sweepDisconnectEvent;
// }

// void resumeWiFiAfterSweep() {
//     Serial.println("Resuming Wi-Fi...");

//     WiFi.setAutoReconnect(true);
//     WiFi.reconnect();
// }

// // void setWiFiIdle(bool idle) {
// //     if (wifiIdle == idle) {
// //         return;
// //     }

// //     if (idle) {
// //         Serial.println();
// //         Serial.println("Entering Wi-Fi idle mode...");

// //         WiFi.setAutoReconnect(false);

// //         // Stop an asynchronous scan if one is running.
// //         if (scanState == HUB_WIFI_SCAN_RUNNING) {
// //             esp_err_t result = esp_wifi_scan_stop();

// //             Serial.printf("Stopping Wi-Fi scan: %s\n",
// //                           esp_err_to_name(result));

// //             WiFi.scanDelete();
// //             scanState = HUB_WIFI_SCAN_IDLE;
// //         }

// //         WiFi.disconnect(false, false);
// //         wifiIdle = true;

// //         Serial.println("Wi-Fi disconnected.");
// //         Serial.println("Wi-Fi driver and radio remain enabled.");
// //         Serial.println("ESP-NOW remains available.");
// //     }
// //     else {
// //         Serial.println();
// //         Serial.println("Leaving Wi-Fi idle mode...");

// //         wifiIdle = false;
// //         WiFi.setAutoReconnect(true);

// //         bool result = WiFi.reconnect();

// //         Serial.printf("Reconnect request: %s\n",
// //                       result ? "accepted" : "failed");
// //     }
// // }

// // bool isWiFiIdle() {
// //     return wifiIdle;
// // }

// // bool getWiFiRadioChannel(uint8_t &channel) {
// //     uint8_t primary;
// //     wifi_second_chan_t secondary;

// //     esp_err_t result = esp_wifi_get_channel(&primary, &secondary);

// //     if (result != ESP_OK) {
// //         return false;
// //     }

// //     channel = primary;
// //     return true;
// // }

// void setWiFiIdle(bool idle) {

//     // Starting the sweep.
//     if (idle) {

//         if (channelSweepState != SWEEP_INACTIVE) {
//             return;
//         }

//         Serial.println();
//         // Serial.println("Entering temporary Wi-Fi idle mode...");

//         // WiFi.setAutoReconnect(false);

//         Serial.println("Entering temporary Wi-Fi idle mode...");

//         // Remember the router's channel before disconnecting.
//         if (WiFi.status() == WL_CONNECTED) {
//             preferredWiFiChannel = WiFi.channel();

//             Serial.printf(
//                 "Saved preferred Wi-Fi channel: %u\n",
//                 preferredWiFiChannel
//             );
//         }

//         WiFi.setAutoReconnect(false);

//         // Stop an unfinished normal Wi-Fi scan, if there is one.
//         if (scanState == HUB_WIFI_SCAN_RUNNING) {
//             // esp_wifi_scan_stop();
//             WiFi.scanDelete();
//             scanState = HUB_WIFI_SCAN_IDLE;
//         }

//         sweepDisconnectEvent = false;

//         Serial.println("Disconnecting from router...");
//         WiFi.disconnect(false, false);

//         // clearDiscoveredSenders();
//         sweepPaused = false;
//         sweepAdvanceRequested = false;

//         channelSweepState = SWEEP_WAITING_FOR_DISCONNECT;

//         return;
//     }

//     // Explicitly cancelling a sweep and reconnecting.
//     if (channelSweepState != SWEEP_INACTIVE) {

//         Serial.println();
//         Serial.println("Channel sweep cancelled.");

//         channelSweepState = SWEEP_INACTIVE;

//         // clearDiscoveredSenders();
//         sweepPaused = false;
//         sweepAdvanceRequested = false;

//         WiFi.setAutoReconnect(true);
//         WiFi.reconnect();
//     }
// }

// bool isWiFiIdle() {
//     return channelSweepState != SWEEP_INACTIVE;
// }

// bool getWiFiRadioChannel(uint8_t &channel) {

//     uint8_t primary;
//     wifi_second_chan_t secondary;

//     // esp_err_t result = esp_wifi_get_channel(&primary, &secondary);

//     // if (result != ESP_OK) {
//     //     return false;
//     // }

//     channel = primary;
//     return true;
// }

// void pauseChannelSweepForDiscovery() {
//     if (channelSweepState == SWEEP_RUNNING) {
//         sweepPaused = true;
//     }
// }

// bool isChannelSweepPaused() {
//     return sweepPaused;
// }

// void continueChannelSweep() {
//     if (channelSweepState == SWEEP_RUNNING && sweepPaused) {
//         sweepPaused = false;
//         sweepAdvanceRequested = true;

//         Serial.println("Discovery acknowledged. Continuing sweep...");
//     }
// }

// bool getPreferredWiFiChannel(uint8_t &channel) {
//     if (preferredWiFiChannel == 0) {
//         return false;
//     }

//     channel = preferredWiFiChannel;
//     return true;
// }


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
