// // #include "espnow.h"
// // #include <WiFi.h>
// // #include <esp_now.h>

// // typedef struct __attribute__((packed)) {
// //   uint8_t  type;
// //   uint32_t walk_id;
// //   uint32_t duration_sec;
// //   uint32_t seconds_ago_started;
// //   uint8_t  is_walking;
// // } leash_packet_t;
 
// // _Static_assert(sizeof(leash_packet_t) == 14, "leash_packet_t niet gepacked");
 
// // leash_packet_t myData;
 
// // void onDataReceived(const uint8_t *mac, const uint8_t *incomingData, int len) {
// //     Serial.print("Sender MAC: ");

// //     for (int i = 0; i < 6; i++) {
// //         Serial.printf("%02X", mac[i]);
// //         if (i < 5) Serial.print(":");
// //     }

// //   if (len != sizeof(leash_packet_t)) {
// //     Serial.printf("Onverwachte lengte: %d (verwacht %d)\n", len, (int)sizeof(leash_packet_t));
// //     return;
// //   }

// //   Serial.println();
// //   memcpy(&myData, incomingData, sizeof(myData));
 
// //   Serial.printf("Bytes received: %d\n", len);
// //   Serial.printf("type: %u\n", (unsigned)myData.type);
// //   Serial.printf("walk_id: %lu\n", (unsigned long)myData.walk_id);
// //   Serial.printf("duur: %lu\n", (unsigned long)myData.duration_sec);
// //   Serial.printf("Tijd geleden gestart: %lu\n", (unsigned long)myData.seconds_ago_started);
// //   Serial.printf("Is het aan het lopen: %u\n", (unsigned)myData.is_walking);
// //   Serial.println();
// // }

// // // typedef struct leash_packet_t {
// // //     uint8_t  type;                
// // //     uint32_t walk_id;            
// // //     uint32_t duration_sec;        
// // //     uint32_t seconds_ago_started; 
// // //     uint8_t  is_walking;         
// // // } leash_packet_t;
 
 
// // // leash_packet_t  myData;
 
// // // void onDataReceived(const uint8_t *mac, const uint8_t *incomingData, int len) {
// // //   memcpy(&myData, incomingData, sizeof(myData));
// // //   Serial.print("Bytes received: ");
// // //   Serial.println(len);
// // //   Serial.print("type:");
// // //   Serial.println(myData.type);
// // //   Serial.print("Walk_id: ");
// // //   Serial.println(myData.walk_id);
// // //   Serial.print("duur: ");
// // //   Serial.println(myData.duration_sec);
// // //   Serial.print("Tijd geleden gestart: ");
// // //   Serial.println(myData.seconds_ago_started);
// // //   Serial.println("Is het aan het lopen: ");
// // //   Serial.println(myData.is_walking);
// // //   Serial.println();
// // // }

// // // // Handle incoming ESP-NOW messages
// // // void onDataReceived(const uint8_t *mac, const uint8_t *data, int len) {

// // //     Serial.println();
// // //     Serial.println("=== ESP-NOW MESSAGE RECEIVED ===");

// // //     Serial.print("Sender MAC: ");

// // //     for (int i = 0; i < 6; i++) {
// // //         Serial.printf("%02X", mac[i]);
// // //         if (i < 5) Serial.print(":");
// // //     }

// // //     Serial.println();

// // //     Serial.print("Message length: ");
// // //     Serial.println(len);

// // //     // Serial.print("Message data: ");

// // //     // for (int i = 0; i < len; i++) {
// // //     //     Serial.print((char)data[i]);
// // //     // }

// // //     Serial.print("Message data: ");

// // //     for (int i = 0; i < len; i++) {
// // //         Serial.print((char)data[i]);
// // //     }

// // //     Serial.println();

// // //     // Print the numerical values
// // //     Serial.print("Decimal values: ");

// // //     for (int i = 0; i < len; i++) {
// // //         Serial.print(data[i]);
// // //         Serial.print(" ");
// // //     }

// // //     Serial.println();

// // //     Serial.println();
// // //     Serial.println("================================");
// // // }

// // // Initialize ESP-NOW
// // void initESPNow() {

// //     Serial.println("Initializing ESP-NOW...");

// //     if (esp_now_init() != ESP_OK) {
// //         Serial.println("ESP-NOW initialization failed!");
// //         return;
// //     }

// //     esp_now_register_recv_cb(onDataReceived);

// //     Serial.println("ESP-NOW initialized successfully!");
// // }


// #include "espnow.h"

// #include <WiFi.h>
// #include <esp_now.h>
// #include <esp_wifi.h>

// #include "wifi.h"

// static unsigned long disconnectTime = 0;
// static bool disconnectTimerStarted = false;

// typedef struct __attribute__((packed)) {
//     uint8_t type;
//     uint32_t walk_id;
//     uint32_t duration_sec;
//     uint32_t seconds_ago_started;
//     uint8_t is_walking;
// } leash_packet_t;

// // _Static_assert(sizeof(leash_packet_t) == 14, "leash_packet_t niet gepacked");

// static leash_packet_t myData;

// // Discovered sender addresses
// static uint8_t discoveredMACs[20][6];
// static int discoveredCount = 0;

// // Sweep settings
// static const unsigned long CHANNEL_DWELL_TIME = 3000;

// static uint8_t homeChannel = 0;
// static uint8_t currentChannel = 0;
// static uint8_t firstChannel = 1;
// static uint8_t lastChannel = 13;

// static unsigned long channelStartTime = 0;

// enum SweepState {
//     SWEEP_IDLE,
//     SWEEP_WAIT_DISCONNECT,
//     SWEEP_LISTENING,
//     SWEEP_FINISHED
// };

// static SweepState sweepState = SWEEP_IDLE;


// // --------------------------------------------------
// // ESP-NOW receive callback
// // --------------------------------------------------

// void onDataReceived(const uint8_t *mac, const uint8_t *incomingData, int len) {

//     // Only discover senders while the channel sweep is active.
//     if (isWiFiIdle()) {

//         bool knownSender = false;

//         for (int i = 0; i < discoveredCount; i++) {
//             if (memcmp(discoveredMACs[i], mac, 6) == 0) {
//                 knownSender = true;
//                 break;
//             }
//         }

//         if (!knownSender && discoveredCount < 20) {

//             memcpy(discoveredMACs[discoveredCount], mac, 6);
//             discoveredCount++;

//             Serial.printf(
//                 "NEW ESP-NOW SENDER FOUND: %02X:%02X:%02X:%02X:%02X:%02X\n",
//                 mac[0], mac[1], mac[2],
//                 mac[3], mac[4], mac[5]
//             );

//             // Pause the sweep until the user acknowledges this sender.
//             pauseChannelSweepForDiscovery();
//         }
//     }

//     // // Check whether we have already seen this sender.
//     // bool knownSender = false;

//     // for (int i = 0; i < discoveredCount; i++) {
//     //     if (memcmp(discoveredMACs[i], mac, 6) == 0) {
//     //         knownSender = true;
//     //         break;
//     //     }
//     // }

//     // // Print each sender only once.
//     // if (!knownSender) {
//     //     Serial.printf(
//     //         "NEW ESP-NOW SENDER: %02X:%02X:%02X:%02X:%02X:%02X\n",
//     //         mac[0], mac[1], mac[2],
//     //         mac[3], mac[4], mac[5]
//     //     );

//     //     if (discoveredCount < 20) {
//     //         memcpy(discoveredMACs[discoveredCount], mac, 6);
//     //         discoveredCount++;
//     //     }
//     // }

//     // Check packet length before interpreting its contents.
//     if (len != sizeof(leash_packet_t)) {
//         Serial.printf(
//             "Unexpected packet length: %d (expected %d)\n",
//             len, (int)sizeof(leash_packet_t)
//         );
//         return;
//     }

//     memcpy(&myData, incomingData, sizeof(myData));

//     Serial.printf("Bytes received: %d\n", len);
//     Serial.printf("Type: %u\n", (unsigned)myData.type);
//     Serial.printf("Walk ID: %lu\n", (unsigned long)myData.walk_id);
//     Serial.printf("Duration: %lu\n", (unsigned long)myData.duration_sec);
//     Serial.printf("Seconds ago started: %lu\n",
//                   (unsigned long)myData.seconds_ago_started);
//     Serial.printf("Is walking: %u\n", (unsigned)myData.is_walking);
//     Serial.println();
// }


// // --------------------------------------------------
// // ESP-NOW initialization
// // --------------------------------------------------

// void initESPNow() {
//     Serial.println("Initializing ESP-NOW...");

//     if (esp_now_init() != ESP_OK) {
//         Serial.println("ESP-NOW initialization failed!");
//         return;
//     }

//     esp_now_register_recv_cb(onDataReceived);

//     Serial.println("ESP-NOW initialized successfully!");
// }

// int getDiscoveredSenderCount() {
//     return discoveredCount;
// }

// bool getDiscoveredSenderMAC(int index, uint8_t mac[6]) {
//     if (index < 0 || index >= discoveredCount) {
//         return false;
//     }

//     memcpy(mac, discoveredMACs[index], 6);
//     return true;
// }
// // --------------------------------------------------
// // Start channel sweep
// // --------------------------------------------------

// // void startChannelSweep() {

// //     if (sweepState != SWEEP_IDLE) {
// //         return;
// //     }

// //     if (!isWiFiConnected()) {
// //         Serial.println("Cannot start sweep: Wi-Fi is not connected.");
// //         return;
// //     }

// //     // Remember the channel used by the access point.
// //     homeChannel = getWiFiChannel();

// //     Serial.println();
// //     Serial.println("================================");
// //     Serial.println("STARTING ESP-NOW CHANNEL SWEEP");
// //     Serial.printf("Original Wi-Fi channel: %u\n", homeChannel);
// //     Serial.println("================================");

// //     // Ask the Wi-Fi driver for its allowed channel range.
// //     wifi_country_t country;

// //     if (esp_wifi_get_country(&country) == ESP_OK) {
// //         firstChannel = country.schan;
// //         lastChannel = country.schan + country.nchan - 1;

// //         Serial.printf(
// //             "Allowed channel range: %u-%u\n",
// //             firstChannel, lastChannel
// //         );
// //     } else {
// //         // Netherlands fallback.
// //         firstChannel = 1;
// //         lastChannel = 13;

// //         Serial.println("Could not read country settings; using channels 1-13.");
// //     }

// //     discoveredCount = 0;

// //     pauseWiFiForSweep();

// //     sweepState = SWEEP_WAIT_DISCONNECT;
// // }

// bool startChannelSweep() {

//     if (sweepState != SWEEP_IDLE) {
//         return false;
//     }

//     if (!isWiFiConnected()) {
//         Serial.println("Cannot start sweep: Wi-Fi is not connected.");
//         return false;
//     }

//     // Remember the channel used by the access point.
//     homeChannel = getWiFiChannel();

//     Serial.println();
//     Serial.println("================================");
//     Serial.println("STARTING ESP-NOW CHANNEL SWEEP");
//     Serial.printf("Original Wi-Fi channel: %u\n", homeChannel);
//     Serial.println("================================");

//     // Get the allowed channel range.
//     wifi_country_t country;

//     if (esp_wifi_get_country(&country) == ESP_OK) {
//         firstChannel = country.schan;
//         lastChannel = country.schan + country.nchan - 1;

//         Serial.printf(
//             "Allowed channel range: %u-%u\n",
//             firstChannel, lastChannel
//         );
//     } else {
//         firstChannel = 1;
//         lastChannel = 13;

//         Serial.println("Could not read country settings; using channels 1-13.");
//     }

//     discoveredCount = 0;

//     // pauseWiFiForSweep();

//     // sweepState = SWEEP_WAIT_DISCONNECT;

//     // return true;

//     sweepState = SWEEP_WAIT_DISCONNECT;

//     if (!pauseWiFiForSweep()) {
//         sweepState = SWEEP_IDLE;
//         return false;
//     }

//     return true;
// }

// // --------------------------------------------------
// // Service channel sweep
// // Call this repeatedly from loop().
// // --------------------------------------------------

// void serviceChannelSweep() {

//     static unsigned long lastChannelPrint = 0;

//     if (millis() - lastChannelPrint >= 1000) {
//         lastChannelPrint = millis();

//         Serial.printf(
//             "DEBUG | State: %d | Expected channel: %u | Actual channel: %u\n",
//             sweepState,
//             currentChannel,
//             WiFi.channel()
//         );
//     }

//     if (sweepState == SWEEP_IDLE ||
//         sweepState == SWEEP_FINISHED) {
//         return;
//     }

    

//     // // Wait until the access point connection is gone.
//     // if (sweepState == SWEEP_WAIT_DISCONNECT) {

//     //     if (WiFi.status() == WL_CONNECTED) {
//     //         return;
//     //     }

//     //     Serial.println("Wi-Fi disconnected. Starting channel sweep.");

//     //     currentChannel = firstChannel;

//     //     esp_err_t result = esp_wifi_set_channel(
//     //         currentChannel,
//     //         WIFI_SECOND_CHAN_NONE
//     //     );

//     //     // if (result != ESP_OK) {
//     //     //     Serial.printf("Channel change failed: %s\n",
//     //     //                 esp_err_to_name(result));
//     //     //     return;
//     //     // }
//     //     if (result != ESP_OK) {
//     //         Serial.printf(
//     //             "Could not set channel %u: %s\n",
//     //             currentChannel, esp_err_to_name(result)
//     //         );

//     //         channelStartTime = millis();
//     //         return;
//     //     }

//     //     Serial.printf("LISTENING ON CHANNEL %u\n", currentChannel);

//     //     channelStartTime = millis();
//     //     sweepState = SWEEP_LISTENING;
//     //     return;
    

//     //     // currentChannel = firstChannel;

//     //     // esp_err_t result = esp_wifi_set_channel(
//     //     //     currentChannel,
//     //     //     WIFI_SECOND_CHAN_NONE
//     //     // );

//     //     // if (result != ESP_OK) {
//     //     //     Serial.printf(
//     //     //         "Could not set channel %u: %s\n",
//     //     //         currentChannel, esp_err_to_name(result)
//     //     //     );
//     //     //     return;
//     //     // }

//     //     // Serial.printf("Listening on channel %u...\n", currentChannel);

//     //     // channelStartTime = millis();
//     //     // sweepState = SWEEP_LISTENING;
//     //     // return;
//     // }

//     if (sweepState == SWEEP_WAIT_DISCONNECT) {

//         // Wait until the station has disconnected from the access point.
//         // if (WiFi.status() == WL_CONNECTED) {
//         //     return;
//         // }
//         if (!isWiFiDisconnectedForSweep()) {
//             return;
//         }

//         // Start a settling timer once disconnection is observed.
//         if (!disconnectTimerStarted) {
//             disconnectTime = millis();
//             disconnectTimerStarted = true;
//             return;
//         }

//         // Give the Wi-Fi driver time to finish the disconnect.
//         if (millis() - disconnectTime < 250) {
//             return;
//         }

//         disconnectTimerStarted = false;

//         currentChannel = firstChannel;

//         esp_err_t result = esp_wifi_set_channel(
//             currentChannel,
//             WIFI_SECOND_CHAN_NONE
//         );

//         if (result != ESP_OK) {
//             Serial.printf(
//                 "Could not set initial channel %u: %s\n",
//                 currentChannel,
//                 esp_err_to_name(result)
//             );
//             return;
//         }

//         Serial.printf("LISTENING ON CHANNEL %u\n", currentChannel);

//         channelStartTime = millis();
//         sweepState = SWEEP_LISTENING;
//         return;
//     }

//     // Listen on the current channel for three seconds.
//     if (sweepState == SWEEP_LISTENING) {

//         if (millis() - channelStartTime < CHANNEL_DWELL_TIME) {
//             return;
//         }

//         currentChannel++;

//         // // All channels checked?
//         // if (currentChannel > lastChannel) {

//         //     Serial.println();
//         //     Serial.println("Channel sweep finished.");
//         //     Serial.printf("Discovered %d sender(s).\n", discoveredCount);

//         //     // Return to the original Wi-Fi channel.
//         //     esp_err_t result = esp_wifi_set_channel(
//         //         homeChannel,
//         //         WIFI_SECOND_CHAN_NONE
//         //     );

//         //     if (result != ESP_OK) {
//         //         Serial.printf(
//         //             "Could not restore channel: %s\n",
//         //             esp_err_to_name(result)
//         //         );
//         //     }

//         //     resumeWiFiAfterSweep();

//         //     sweepState = SWEEP_FINISHED;

//         //     Serial.println("Wi-Fi reconnection requested.");
//         //     return;
//         // }
//         if (currentChannel > lastChannel) {
//             Serial.println();
//             Serial.println("Channel sweep complete. Starting again.");

//             currentChannel = firstChannel;

//             esp_err_t result = esp_wifi_set_channel(
//                 currentChannel,
//                 WIFI_SECOND_CHAN_NONE
//             );

//             if (result != ESP_OK) {
//                 Serial.printf(
//                     "Could not restart sweep: %s\n",
//                     esp_err_to_name(result)
//                 );
//                 return;
//             }

//             Serial.printf("LISTENING ON CHANNEL %u\n", currentChannel);

//             channelStartTime = millis();
//             return;
//         }

//         // Move to the next channel.
//         esp_err_t result = esp_wifi_set_channel(
//             currentChannel,
//             WIFI_SECOND_CHAN_NONE
//         );

//         // if (result != ESP_OK) {
//         //     Serial.printf(
//         //         "Could not set channel %u: %s\n",
//         //         currentChannel, esp_err_to_name(result)
//         //     );

//         //     // Skip this channel and try the next one.
//         //     currentChannel++;
//         //     return;
//         // }

//         if (result != ESP_OK) {
//             Serial.printf("Could not set channel %u: %s\n",
//                         currentChannel, esp_err_to_name(result));

//             // Move on exactly once; don't retry the failed channel forever.
//             channelStartTime = millis();
//             return;
//         }

//         Serial.printf("Listening on channel %u...\n", currentChannel);
//         channelStartTime = millis();
//     }
// }

// void clearDiscoveredSenders() {
//     discoveredCount = 0;
//     memset(discoveredMACs, 0, sizeof(discoveredMACs));
// }


#include "espnow.h"

#include <esp_now.h>
#include <string.h>

// The packet structure received from the other ESP32 devices.
typedef struct __attribute__((packed)) {
    uint8_t type;
    uint32_t walk_id;
    uint32_t duration_sec;
    uint32_t seconds_ago_started;
    uint8_t is_walking;
} leash_packet_t;

static_assert(sizeof(leash_packet_t) == 14,
              "leash_packet_t has an unexpected size");


// --------------------------------------------------
// ESP-NOW receive callback
// --------------------------------------------------

static void onDataReceived(
    const uint8_t *mac,
    const uint8_t *incomingData,
    int len
) {
    // Check packet length before interpreting its contents.
    if (len != sizeof(leash_packet_t)) {
        Serial.printf(
            "Unexpected packet length: %d (expected %d)\n",
            len,
            (int)sizeof(leash_packet_t)
        );
        return;
    }

    leash_packet_t myData;
    memcpy(&myData, incomingData, sizeof(myData));

    Serial.printf(
        "Sender MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
        mac[0], mac[1], mac[2],
        mac[3], mac[4], mac[5]
    );

    Serial.printf("Bytes received: %d\n", len);
    Serial.printf("Type: %u\n", (unsigned)myData.type);
    Serial.printf("Walk ID: %lu\n", (unsigned long)myData.walk_id);
    Serial.printf("Duration: %lu\n", (unsigned long)myData.duration_sec);
    Serial.printf(
        "Seconds ago started: %lu\n",
        (unsigned long)myData.seconds_ago_started
    );
    Serial.printf("Is walking: %u\n", (unsigned)myData.is_walking);
    Serial.println();
}


// --------------------------------------------------
// ESP-NOW initialization
// --------------------------------------------------

void initESPNow() {
    Serial.println("Initializing ESP-NOW...");

    if (esp_now_init() != ESP_OK) {
        Serial.println("ESP-NOW initialization failed!");
        return;
    }

    esp_now_register_recv_cb(onDataReceived);

    Serial.println("ESP-NOW initialized successfully!");
}