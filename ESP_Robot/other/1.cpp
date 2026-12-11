
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <cstring>

uint8_t macbridge[6] = {
    0x2C, 0xBC, 0xBB, 0xB5, 0x97, 0xE4
};

const char balasan[] = "MESSAGE TERIMA";
bool nerima = false;

uint8_t dataBuffer[250];
int datalen = 0;

void terima(const uint8_t *mac,const uint8_t *data, int len) {
    if (memcmp(mac, macbridge, 6) != 0 ||
        len <= 0 || len > 250 || nerima)
        return;


    memcpy(dataBuffer, data, len);
    datalen = len;
    nerima = true;
}

void setup() {
    Serial.begin(115200);
    WiFi.mode(WIFI_STA);

    esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

    if (esp_now_init() != ESP_OK) {
        Serial.println("ERROR:ESPNOW_INIT");
        return;
    }

    esp_now_register_recv_cb(terima);

    esp_now_peer_info_t peer{};
    memcpy(peer.peer_addr, macbridge, 6);
    peer.channel = 1;
    peer.ifidx = WIFI_IF_STA;
    peer.encrypt = false;

    if (esp_now_add_peer(&peer) != ESP_OK) {
        Serial.println("ERROR:PEER");
        return;
    }

    Serial.println("ROBOT_READY");
}

void loop() {
    if (nerima) {
        nerima = false;

        Serial.print("Received command: ");
        Serial.write(dataBuffer, datalen);
        Serial.println();

        esp_now_send(macbridge,(const uint8_t *)balasan,strlen(balasan));
    }
}
