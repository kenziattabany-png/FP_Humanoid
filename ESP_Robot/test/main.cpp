
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <ESP32Servo.h>
#include <ArduinoJson.h>
#include <cstring>

// =====================================================
// ESP-NOW CONFIGURATION
// =====================================================

static const uint8_t MAC_BRIDGE[6] = {
    0x7C, 0x4F, 0xAD, 0xBB, 0xF0, 0x28
};

static const uint8_t MAC_ROBOT[6] = {
    0x2C, 0xBC, 0xBB, 0xB5, 0x97, 0xE4
};

const size_t MAX_PACKET_SIZE = 250;
const int WIFI_CHANNEL = 1;

// =====================================================
// SERVO CONFIGURATION
// =====================================================

// Do not use MAX_SERVOS: ESP32Servo defines that macro.
const int MY_MAX_SERVOS = 16;

const int ALLOWED_PINS[] = {19, 21, 22, 18, 5, 17, 16, 4};
const int ALLOWED_PIN_COUNT = 8;

Servo servos[MY_MAX_SERVOS];
float currentAngles[MY_MAX_SERVOS];

int activeServoCount = 0;

// =====================================================
// RECEIVE BUFFER
// =====================================================

char receivedJSON[MAX_PACKET_SIZE + 1];

volatile bool packetReady = false;
volatile int receivedLength = 0;

portMUX_TYPE packetMux = portMUX_INITIALIZER_UNLOCKED;

// =====================================================
// STATUS RESPONSE
// =====================================================

void sendStatus(const char* message) {
    Serial.print("Robot status: ");
    Serial.println(message);

    esp_err_t result = esp_now_send(
        MAC_BRIDGE,
        (const uint8_t*)message,
        strlen(message)
    );

    if (result != ESP_OK) {
        Serial.print("Status send failed: ");
        Serial.println((int)result);
    }
}

// =====================================================
// ESP-NOW RECEIVE CALLBACK
// Compatible with older Arduino-ESP32 core 2.x
// =====================================================

void onDataReceived(
    const uint8_t* mac,
    const uint8_t* data,
    int len
) {
    if (mac == nullptr || data == nullptr || len <= 0) {
        return;
    }

    // Accept data only from the bridge.
    if (memcmp(mac, MAC_BRIDGE, 6) != 0) {
        return;
    }

    // Reject oversized packets.
    if (len > (int)MAX_PACKET_SIZE) {
        return;
    }

    portENTER_CRITICAL(&packetMux);

    // One pending command at a time.
    if (!packetReady) {
        memcpy(receivedJSON, data, len);
        receivedJSON[len] = '\0';

        receivedLength = len;
        packetReady = true;
    }

    portEXIT_CRITICAL(&packetMux);
}

// =====================================================
// PIN VALIDATION
// =====================================================

bool isAllowedPin(int pin) {
    for (int i = 0; i < ALLOWED_PIN_COUNT; i++) {
        if (ALLOWED_PINS[i] == pin) {
            return true;
        }
    }

    return false;
}

// =====================================================
// JSON VALIDATION
// =====================================================

bool validateMotion(JsonDocument& doc) {
    if (!doc["pins"].is<JsonArray>()) {
        Serial.println("ERROR: Missing pins array.");
        return false;
    }

    if (!doc["frames"].is<JsonArray>()) {
        Serial.println("ERROR: Missing frames array.");
        return false;
    }

    JsonArray pins = doc["pins"].as<JsonArray>();
    JsonArray frames = doc["frames"].as<JsonArray>();

    int count = pins.size();

    if (count == 0 || count > MY_MAX_SERVOS) {
        Serial.println("ERROR: Invalid servo count.");
        return false;
    }

    // Validate all pins and reject duplicates.
    for (int i = 0; i < count; i++) {
        if (!pins[i].is<int>()) {
            Serial.println("ERROR: Invalid pin.");
            return false;
        }

        int pin = pins[i].as<int>();

        if (!isAllowedPin(pin)) {
            Serial.println("ERROR: Pin not allowed.");
            return false;
        }

        for (int j = 0; j < i; j++) {
            if (pins[j].as<int>() == pin) {
                Serial.println("ERROR: Duplicate pin.");
                return false;
            }
        }
    }

    if (frames.size() == 0) {
        Serial.println("ERROR: No frames.");
        return false;
    }

    // Validate every frame before moving any servo.
    for (JsonObject frame : frames) {
        if (!frame["duration"].is<unsigned long>()) {
            Serial.println("ERROR: Invalid duration.");
            return false;
        }

        unsigned long duration =
            frame["duration"].as<unsigned long>();

        if (duration == 0 || duration > 60000UL) {
            Serial.println("ERROR: Duration out of range.");
            return false;
        }

        if (!frame["angles"].is<JsonArray>()) {
            Serial.println("ERROR: Missing angles.");
            return false;
        }

        JsonArray angles = frame["angles"].as<JsonArray>();

        if (angles.size() != count) {
            Serial.println("ERROR: Angle count mismatch.");
            return false;
        }

        for (JsonVariant angle : angles) {
            if (!angle.is<int>()) {
                Serial.println("ERROR: Invalid angle.");
                return false;
            }

            int value = angle.as<int>();

            if (value < 0 || value > 180) {
                Serial.println("ERROR: Angle out of range.");
                return false;
            }
        }
    }

    return true;
}

// =====================================================
// CONFIGURE SERVOS
// =====================================================

void configureServos(JsonArray pins) {
    for (int i = 0; i < activeServoCount; i++) {
        servos[i].detach();
    }

    activeServoCount = pins.size();

    for (int i = 0; i < activeServoCount; i++) {
        int pin = pins[i].as<int>();

        servos[i].setPeriodHertz(50);
        servos[i].attach(pin, 500, 2500);

        currentAngles[i] = 90;
        servos[i].write(90);
    }

    delay(300);
}

// =====================================================
// MOTION PLAYER
// =====================================================

bool runMotion(JsonDocument& doc) {
    JsonArray pins = doc["pins"].as<JsonArray>();
    JsonArray frames = doc["frames"].as<JsonArray>();

    Serial.println();
    Serial.println("Running received motion...");

    configureServos(pins);

    for (JsonObject frame : frames) {
        unsigned long duration =
            frame["duration"].as<unsigned long>();

        JsonArray angles = frame["angles"].as<JsonArray>();

        float startAngles[MY_MAX_SERVOS];

        for (int i = 0; i < activeServoCount; i++) {
            startAngles[i] = currentAngles[i];
        }

        unsigned long startTime = millis();
        unsigned long lastUpdate = 0;

        while (millis() - startTime < duration) {
            unsigned long now = millis();

            if (now - lastUpdate >= 20) {
                lastUpdate = now;

                float progress =
                    (float)(now - startTime) / duration;

                if (progress > 1.0f) {
                    progress = 1.0f;
                }

                for (int i = 0; i < activeServoCount; i++) {
                    int targetAngle = angles[i].as<int>();

                    float angle = startAngles[i] +
                        (targetAngle - startAngles[i]) * progress;

                    servos[i].write((int)angle);
                }
            }

            delay(1);
        }

        // Lock in the exact target angles.
        for (int i = 0; i < activeServoCount; i++) {
            currentAngles[i] = angles[i].as<int>();
            servos[i].write((int)currentAngles[i]);
        }
    }

    Serial.println("Motion finished.");
    return true;
}

// =====================================================
// PROCESS RECEIVED JSON
// =====================================================

void processMotion(char* json, int length) {
    Serial.println();
    Serial.println("JSON received from bridge:");
    Serial.write((const uint8_t*)json, length);
    Serial.println();

    JsonDocument doc;

    DeserializationError error =
        deserializeJson(doc, json, length);

    if (error) {
        Serial.print("JSON parsing failed: ");
        Serial.println(error.c_str());

        sendStatus("ERROR:JSON");
        return;
    }

    if (!validateMotion(doc)) {
        sendStatus("ERROR:VALIDATION");
        return;
    }

    if (runMotion(doc)) {
        sendStatus("DONE");
    } else {
        sendStatus("ERROR:EXECUTION");
    }
}

// =====================================================
// ESP-NOW SETUP
// =====================================================

bool setupESPNow() {
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();

    if (esp_wifi_set_channel(
            WIFI_CHANNEL,
            WIFI_SECOND_CHAN_NONE
        ) != ESP_OK) {
        Serial.println("Failed to set Wi-Fi channel.");
        return false;
    }

    Serial.print("Robot MAC: ");
    Serial.println(WiFi.macAddress());

    if (esp_now_init() != ESP_OK) {
        Serial.println("ESP-NOW initialization failed.");
        return false;
    }

    esp_now_peer_info_t peer = {};
    memcpy(peer.peer_addr, MAC_BRIDGE, 6);
    peer.channel = WIFI_CHANNEL;
    peer.encrypt = false;

    if (esp_now_add_peer(&peer) != ESP_OK) {
        Serial.println("Failed to add bridge peer.");
        return false;
    }

    esp_now_register_recv_cb(onDataReceived);

    Serial.println("ESP-NOW ready.");
    return true;
}

// =====================================================
// SETUP
// =====================================================

void setup() {
    Serial.begin(115200);
    delay(1000);

    for (int i = 0; i < MY_MAX_SERVOS; i++) {
        currentAngles[i] = 90;
    }

    Serial.println();
    Serial.println("=== ESP32 ROBOT ===");

    if (!setupESPNow()) {
        Serial.println("Robot setup failed.");
        return;
    }

    Serial.println("Waiting for JSON from bridge...");
}

// =====================================================
// LOOP
// =====================================================

void loop() {
    char localJSON[MAX_PACKET_SIZE + 1];
    int localLength = 0;
    bool hasPacket = false;

    portENTER_CRITICAL(&packetMux);

    if (packetReady) {
        localLength = receivedLength;

        memcpy(
            localJSON,
            receivedJSON,
            localLength + 1
        );

        packetReady = false;
        hasPacket = true;
    }

    portEXIT_CRITICAL(&packetMux);

    if (hasPacket) {
        processMotion(localJSON, localLength);
    }

    delay(1);
}
