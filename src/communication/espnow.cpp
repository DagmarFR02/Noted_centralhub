// #include "espnow.h"

// #include <esp_now.h>
// #include <string.h>

// // The packet structure received from the other ESP32 devices.
// typedef struct __attribute__((packed)) {
//     uint8_t type;
//     uint32_t walk_id;
//     uint32_t duration_sec;
//     uint32_t seconds_ago_started;
//     uint8_t is_walking;
// } leash_packet_t;

// static_assert(sizeof(leash_packet_t) == 14,
//               "leash_packet_t has an unexpected size");


// // --------------------------------------------------
// // ESP-NOW receive callback
// // --------------------------------------------------

// static void onDataReceived(
//     const uint8_t *mac,
//     const uint8_t *incomingData,
//     int len
// ) {
//     // Check packet length before interpreting its contents.
//     if (len != sizeof(leash_packet_t)) {
//         Serial.printf(
//             "Unexpected packet length: %d (expected %d)\n",
//             len,
//             (int)sizeof(leash_packet_t)
//         );
//         return;
//     }

//     leash_packet_t myData;
//     memcpy(&myData, incomingData, sizeof(myData));

//     Serial.printf(
//         "Sender MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
//         mac[0], mac[1], mac[2],
//         mac[3], mac[4], mac[5]
//     );

//     Serial.printf("Bytes received: %d\n", len);
//     Serial.printf("Type: %u\n", (unsigned)myData.type);
//     Serial.printf("Walk ID: %lu\n", (unsigned long)myData.walk_id);
//     Serial.printf("Duration: %lu\n", (unsigned long)myData.duration_sec);
//     Serial.printf(
//         "Seconds ago started: %lu\n",
//         (unsigned long)myData.seconds_ago_started
//     );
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

#include "espnow.h"
#include "storage/preferences.h"

#include <esp_now.h>
#include <WiFi.h>
#include <string.h>

// --------------------------------------------------
// Packet definitions
// --------------------------------------------------

static constexpr uint8_t PACKET_DISCOVERY_REQUEST  = 1;
static constexpr uint8_t PACKET_DISCOVERY_RESPONSE = 2;
static constexpr uint8_t PACKET_REMOVE_REQUEST     = 0;

static constexpr unsigned long DISCOVERY_DURATION = 10000;
static constexpr uint8_t MAX_DISCOVERED_STATIONS = 10;

// static uint8_t discovered_count = 0;
static uint8_t saved_discovered_count = 0;

// Existing leash packet.
typedef struct __attribute__((packed)) {
    uint8_t type;
    uint32_t walk_id;
    uint32_t duration_sec;
    uint32_t seconds_ago_started;
    uint8_t is_walking;
} leash_packet_t;

static_assert(sizeof(leash_packet_t) == 14,
              "leash_packet_t has an unexpected size");

// Discovery request includes the display's MAC address.
typedef struct __attribute__((packed)) {
    uint8_t type;
    uint8_t display_mac[6];
} discovery_request_t;

// Discovery response only needs its packet type.
// The sender's MAC is supplied by ESP-NOW itself.

// --------------------------------------------------
// Discovery state
// --------------------------------------------------

static uint8_t display_mac[6];

static uint8_t discovered_macs[MAX_DISCOVERED_STATIONS][6];
static uint8_t discovered_count = 0;

static bool discovery_running = false;
static unsigned long discovery_started = 0;

// Protect shared discovery data between the ESP-NOW
// callback and the normal display loop.
static portMUX_TYPE discovery_mux = portMUX_INITIALIZER_UNLOCKED;

// Broadcast MAC address.
static const uint8_t broadcast_mac[6] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};


// --------------------------------------------------
// Add discovered station
// --------------------------------------------------

static void addDiscoveredStation(const uint8_t *mac) {
    portENTER_CRITICAL(&discovery_mux);

    if (!discovery_running) {
        portEXIT_CRITICAL(&discovery_mux);
        return;
    }

    // Ignore devices we've already discovered.
    for (uint8_t i = 0; i < discovered_count; i++) {
        if (memcmp(discovered_macs[i], mac, 6) == 0) {
            portEXIT_CRITICAL(&discovery_mux);
            return;
        }
    }

    if (discovered_count < MAX_DISCOVERED_STATIONS) {
        memcpy(
            discovered_macs[discovered_count],
            mac,
            6
        );

        discovered_count++;

        portEXIT_CRITICAL(&discovery_mux);

        Serial.printf(
            "Discovered docking station: "
            "%02X:%02X:%02X:%02X:%02X:%02X\n",
            mac[0], mac[1], mac[2],
            mac[3], mac[4], mac[5]
        );

        return;
    }

    portEXIT_CRITICAL(&discovery_mux);

    Serial.println("Discovery list is full!");
}


// --------------------------------------------------
// ESP-NOW receive callback
// --------------------------------------------------

static void onDataReceived(
    const uint8_t *mac,
    const uint8_t *incomingData,
    int len
) {
    if (len < 1) {
        return;
    }

    uint8_t packet_type = incomingData[0];

    addDiscoveredStation(mac);

    // Existing leash packet handling.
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

    // Retrieve the display's own MAC address.
    WiFi.macAddress(display_mac);

    Serial.printf(
        "Display MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
        display_mac[0], display_mac[1], display_mac[2],
        display_mac[3], display_mac[4], display_mac[5]
    );

    // Register the broadcast address as a peer.
    esp_now_peer_info_t peer_info = {};

    memcpy(peer_info.peer_addr, broadcast_mac, 6);

    // Channel 0 means use the current Wi-Fi channel.
    peer_info.channel = 1;
    peer_info.encrypt = false;

    esp_err_t peer_result = esp_now_add_peer(&peer_info);

    if (peer_result != ESP_OK &&
        peer_result != ESP_ERR_ESPNOW_EXIST) {
        Serial.printf(
            "Failed to add broadcast peer: %d\n",
            peer_result
        );
        return;
    }

    esp_now_register_recv_cb(onDataReceived);

    Serial.println("ESP-NOW initialized successfully!");
}


// --------------------------------------------------
// Start discovery
// --------------------------------------------------

void startDiscovery() {
    portENTER_CRITICAL(&discovery_mux);

    discovered_count = 0;
    saved_discovered_count = 0;
    discovery_running = true;
    discovery_started = millis();

    portEXIT_CRITICAL(&discovery_mux);

    discovery_request_t request;

    request.type = PACKET_DISCOVERY_REQUEST;

    memcpy(
        request.display_mac,
        display_mac,
        6
    );

    Serial.println();
    Serial.println("Starting docking station discovery...");

    esp_err_t result = esp_now_send(
        broadcast_mac,
        (const uint8_t *)&request,
        sizeof(request)
    );

    if (result != ESP_OK) {
        Serial.printf(
            "Discovery broadcast failed: %d\n",
            result
        );

        portENTER_CRITICAL(&discovery_mux);
        discovery_running = false;
        portEXIT_CRITICAL(&discovery_mux);

        return;
    }

    Serial.println("Discovery request broadcast!");
}


// --------------------------------------------------
// Discovery timer
// --------------------------------------------------

// void espnowLoop() {
//     portENTER_CRITICAL(&discovery_mux);

//     if (discovery_running &&
//         millis() - discovery_started >= DISCOVERY_DURATION) {

//         discovery_running = false;

//         portEXIT_CRITICAL(&discovery_mux);

//         Serial.println("Docking station discovery finished.");
//         return;
//     }

//     portEXIT_CRITICAL(&discovery_mux);
// }

void espnowLoop() {

    // Save newly discovered MAC addresses outside
    // the ESP-NOW receive callback.

    uint8_t count = getDiscoveredCount();

    while (saved_discovered_count < count) {

        uint8_t mac[6];

        if (!getDiscoveredMac(saved_discovered_count, mac)) {
            break;
        }

        bool already_saved = false;

        // Check existing saved addresses for duplicates.
        uint8_t stored_count = loadStationMacCount();

        for (uint8_t i = 0; i < stored_count; i++) {
            uint8_t stored_mac[6];

            if (loadStationMac(i, stored_mac) &&
                memcmp(mac, stored_mac, 6) == 0) {

                already_saved = true;
                break;
            }
        }

        // Save only if this MAC isn't already stored.
        if (!already_saved) {
            saveStationMac(stored_count, mac);

            Serial.println("Saved docking station MAC:");
            Serial.printf(
                "%02X:%02X:%02X:%02X:%02X:%02X\n",
                mac[0], mac[1], mac[2],
                mac[3], mac[4], mac[5]
            );
        }

        saved_discovered_count++;
    }

    // Existing discovery timer.
    portENTER_CRITICAL(&discovery_mux);

    if (discovery_running &&
        millis() - discovery_started >= DISCOVERY_DURATION) {

        discovery_running = false;

        portEXIT_CRITICAL(&discovery_mux);

        Serial.println("Docking station discovery finished.");
        return;
    }

    portEXIT_CRITICAL(&discovery_mux);
}


// --------------------------------------------------
// Discovery information for display.cpp
// --------------------------------------------------

bool isDiscoveryRunning() {
    portENTER_CRITICAL(&discovery_mux);
    bool result = discovery_running;
    portEXIT_CRITICAL(&discovery_mux);

    return result;
}


uint8_t getDiscoveredCount() {
    portENTER_CRITICAL(&discovery_mux);
    uint8_t result = discovered_count;
    portEXIT_CRITICAL(&discovery_mux);

    return result;
}


bool getDiscoveredMac(uint8_t index, uint8_t mac[6]) {
    portENTER_CRITICAL(&discovery_mux);

    if (index >= discovered_count) {
        portEXIT_CRITICAL(&discovery_mux);
        return false;
    }

    memcpy(mac, discovered_macs[index], 6);

    portEXIT_CRITICAL(&discovery_mux);

    return true;
}


void getDisplayMac(uint8_t mac[6]) {
    memcpy(mac, display_mac, 6);
}

void disconnectStations() {
    uint8_t message = PACKET_REMOVE_REQUEST;

    esp_err_t result = esp_now_send(
        broadcast_mac,
        &message,
        sizeof(message)
    );

    if (result == ESP_OK) {
        Serial.println("Disconnect broadcast sent (type 0).");

        clearAllStationMacs();

        portENTER_CRITICAL(&discovery_mux);
        discovered_count = 0;
        saved_discovered_count = 0;
        portEXIT_CRITICAL(&discovery_mux);

        Serial.println("Saved docking station list cleared.");
    } else {
        Serial.println("Disconnect broadcast failed!");
    }
}