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