#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <cstring>

//Konfigurasi

static const uint8_t macbridge[6] = {
    0x7C, 0x4F, 0xAD, 0xBB, 0xF0, 0x28
};

static const uint8_t macrobot[6] = {
    0x2C, 0xBC, 0xBB, 0xB5, 0x97, 0xE4
};

static constexpr uint8_t wifichannel = 1;
static constexpr int maxpay = 250;
static constexpr unsigned long timeout = 10000;

//Paket

struct EspNowPacket {
    uint8_t data[maxpay];
    int len;
};

static QueueHandle_t responseQueue = nullptr;

static char commandBuffer[maxpay + 1];
static int commandLength = 0;
static bool discardLine = false;

static bool waitingForResponse = false;
static unsigned long commandStartTime = 0;



void onDataReceived(const uint8_t *mac,const uint8_t *data,int len) {
    if (mac == nullptr || data == nullptr || memcmp(mac, macrobot, 6) != 0 || len <= 0 || len > maxpay) {
        return;
    }

    EspNowPacket packet{};
    memcpy(packet.data, data, len);
    packet.len = len;
    if (xQueueSend(responseQueue, &packet, 0) != pdTRUE) {
    }
}


void processCommand() {
    if (commandLength == 0) {
        return;
    }
    commandBuffer[commandLength] = '\0';

    if (waitingForResponse) {
        Serial.println("ERROR:BUSY");
        commandLength = 0;
        return;
    }

    waitingForResponse = true;
    commandStartTime = millis();

    esp_err_t result = esp_now_send(macrobot,reinterpret_cast<const uint8_t *>(commandBuffer),commandLength);
    if (result != ESP_OK) {
        waitingForResponse = false;
        Serial.println("ERROR:SEND");
    }

    commandLength = 0;
}

void processSerialInput() {
    while (Serial.available() > 0) {
        char c = static_cast<char>(Serial.read());

        if (c == '\n' || c == '\r') {
            if (discardLine) {
                discardLine = false;
                commandLength = 0;
                continue;
            }

            processCommand();
            continue;
        }

        if (discardLine) {
            continue;
        }

        if (commandLength < maxpay) {
            commandBuffer[commandLength++] = c;
        } else {
            commandLength = 0;
            discardLine = true;
            Serial.println("ERROR:TOO_LONG");
        }
    }
}

void processRobotResponse() {
    EspNowPacket packet{};

    while (xQueueReceive(responseQueue, &packet, 0) == pdTRUE) {
        if (!waitingForResponse) {
            continue;
        }

        Serial.write(packet.data, packet.len);
        Serial.println();

        waitingForResponse = false;
    }
}


void setup() {
    Serial.begin(115200);

    WiFi.mode(WIFI_STA);

    if (esp_wifi_set_mac(WIFI_IF_STA, macbridge) != ESP_OK) {
        Serial.println("ERROR:MAC");
        return;
    }

    if (esp_wifi_set_channel(
            wifichannel, WIFI_SECOND_CHAN_NONE) != ESP_OK) {
        Serial.println("ERROR:CHANNEL");
        return;
    }

    responseQueue = xQueueCreate(4, sizeof(EspNowPacket));

    if (responseQueue == nullptr) {
        Serial.println("ERROR:QUEUE");
        return;
    }

    if (esp_now_init() != ESP_OK) {
        Serial.println("ERROR:ESPNOW_INIT");
        return;
    }

    if (esp_now_register_recv_cb(onDataReceived) != ESP_OK) {
        Serial.println("ERROR:RECV_CB");
        return;
    }

    esp_now_peer_info_t peer{};

    memcpy(peer.peer_addr, macrobot, 6);
    peer.channel = wifichannel;
    peer.ifidx = WIFI_IF_STA;
    peer.encrypt = false;

    if (esp_now_add_peer(&peer) != ESP_OK) {
        Serial.println("ERROR:PEER");
        return;
    }

    Serial.println("BRIDGE_READY");
}

void loop() {
    processSerialInput();
    processRobotResponse();

    if (waitingForResponse &&
        millis() - commandStartTime >= timeout) {
        waitingForResponse = false;
        Serial.println("ERROR:TIMEOUT");
    }

    delay(1);
}


