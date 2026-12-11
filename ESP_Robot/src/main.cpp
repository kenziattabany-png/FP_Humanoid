#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <ESP32Servo.h>
#include <ArduinoJson.h>

static const uint8_t macBridge[6] = {
    0x7C, 0x4F, 0xAD, 0xBB, 0xF0, 0x28
};

Servo servo[16];
int pinServo[16];
float sudutServo[16];
int jumlahServo = 0;

uint8_t bufferData[250];
volatile int panjangData = 0;
volatile bool adaData = false;

//menyimpan data
void terima(const uint8_t *macPengirim, const uint8_t *dataMasuk, int panjang) {
    if (adaData || panjang <= 0 || panjang > 250)
        return;
    if (memcmp(macPengirim, macBridge, 6) != 0)
        return;

    memcpy(bufferData, dataMasuk, panjang);
    panjangData = panjang;
    adaData = true;
}

//periksa
bool validation(JsonArrayConst daftarPin, JsonArrayConst daftarFrame) {
    if (daftarPin.isNull() || daftarPin.size() == 0 || daftarPin.size() > 16)
        return false;
    if (daftarFrame.isNull() || daftarFrame.size() == 0 || daftarFrame.size() > 100)
        return false;

    for (size_t i = 0; i < daftarPin.size(); i++) {
        if (!daftarPin[i].is<int>())
            return false;

        int pin = daftarPin[i].as<int>();
        if (pin < 0 || pin > 33)
            return false;

        for (size_t j = 0; j < i; j++) {
            if (daftarPin[j].as<int>() == pin)
                return false;
        }
    }

    for (JsonObjectConst frame : daftarFrame) {
        JsonArrayConst daftarSudut = frame["angles"];
        unsigned long durasi = frame["duration"] | 0UL;

        if (daftarSudut.isNull() || daftarSudut.size() != daftarPin.size())
            return false;
        if (durasi == 0 || durasi > 60000)
            return false;

        for (JsonVariantConst v : daftarSudut) {
            if (!v.is<float>())
                return false;

            float sudut = v.as<float>();
            if (sudut < 0.0f || sudut > 180.0f)
                return false;
        }
    }
    return true;
}

bool confservo(JsonArrayConst daftarPin) {
    int jumlah = daftarPin.size();

    for (int i = 0; i < jumlah; i++) {
        int pin = daftarPin[i].as<int>();

        if (pinServo[i] != pin || !servo[i].attached()) {
            if (servo[i].attached())
                servo[i].detach();

            pinServo[i] = pin;
            sudutServo[i] = 90.0f;

            servo[i].setPeriodHertz(50);
            if (servo[i].attach(pin, 500, 2400) < 0)
                return false;
            servo[i].write(90);
        }
    }

    for (int i = jumlah; i < jumlahServo; i++) {
        servo[i].detach();
        pinServo[i] = -1;
    }

    jumlahServo = jumlah;
    return true;
}

void jalankanFrame(JsonArrayConst daftarSudut, unsigned long durasi) {
    float sudutAwal[16];

    for (int i = 0; i < jumlahServo; i++) {
        sudutAwal[i] = sudutServo[i];
    }

    unsigned long waktuMulai = millis();
    unsigned long waktuLewat;

    //interpolasi
    while ((waktuLewat = millis() - waktuMulai) < durasi) {
        float progres = (float)waktuLewat / durasi;

        for (int i = 0; i < jumlahServo; i++) {
            float sudutTarget = daftarSudut[i].as<float>();
            servo[i].write((int)(sudutAwal[i] + (sudutTarget - sudutAwal[i]) * progres));
        }
        delay(20);
    }

    for (int i = 0; i < jumlahServo; i++) {
        sudutServo[i] = daftarSudut[i].as<float>();
        servo[i].write((int)sudutServo[i]);
    }
}

bool bacajson(const uint8_t *dataMasuk, int panjang) {
    JsonDocument dokumen;
    if (deserializeJson(dokumen, dataMasuk, panjang))
        return false;

    JsonObjectConst akar = dokumen.as<JsonObjectConst>();
    if (akar.isNull())
        return false;

    //{"pins":[],"frames":[]}/{"W":{"pins":[],"frames":[]}}
    JsonObjectConst gerakan = akar;

    if (!akar["pins"].is<JsonArrayConst>()) {
        if (akar.size() != 1)
            return false;
        gerakan = (*akar.begin()).value().as<JsonObjectConst>();
    }

    JsonArrayConst daftarPin = gerakan["pins"];
    JsonArrayConst daftarFrame = gerakan["frames"];

    if (!validation(daftarPin, daftarFrame))
        return false;
    if (!confservo(daftarPin))
        return false;

    for (JsonObjectConst frame : daftarFrame) {
        jalankanFrame(frame["angles"], frame["duration"].as<unsigned long>());
    }
    return true;
}

//mulai ESP-NOW, dengan pesan diagnostik
bool mulaiEspNow() {
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    delay(100);

    esp_wifi_set_promiscuous(true);
    esp_err_t ch = esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
    esp_wifi_set_promiscuous(false);

    if (ch != ESP_OK) {
        Serial.printf("ERROR:CHANNEL %d\n", ch);
        return false;
    }

    if (esp_now_init() != ESP_OK) {
        Serial.println("ERROR:ESPNOW_INIT");
        return false;
    }

    if (esp_now_register_recv_cb(terima) != ESP_OK) {
        Serial.println("ERROR:RECV_CB");
        return false;
    }

    esp_now_peer_info_t perangkatBridge = {};
    memcpy(perangkatBridge.peer_addr, macBridge, 6);
    perangkatBridge.channel = 1;
    perangkatBridge.encrypt = false;

    esp_err_t hasilPeer = esp_now_add_peer(&perangkatBridge);
    if (hasilPeer != ESP_OK) {
        Serial.printf("ERROR:PEER %d\n", hasilPeer);
        return false;
    }

    Serial.println("ROBOT_READY");
    Serial.print("Robot MAC: ");
    Serial.println(WiFi.macAddress());

    return true;
}

void setup() {
    Serial.begin(115200);
    delay(500);

    for (int i = 0; i < 16; i++) {
        pinServo[i] = -1;
        sudutServo[i] = 90.0f;
    }

    //wajib untuk ESP32Servo
    ESP32PWM::allocateTimer(0);
    ESP32PWM::allocateTimer(1);
    ESP32PWM::allocateTimer(2);
    ESP32PWM::allocateTimer(3);
    
}

void loop() {
    if (!adaData) {
        delay(1);
        return;
    }

    bool berhasil = bacajson(bufferData, panjangData);
    esp_now_send(macBridge, (const uint8_t *)(berhasil ? "DONE" : "ERROR:INVALID_MOTION"),
                 strlen(berhasil ? "DONE" : "ERROR:INVALID_MOTION") + 1);

    adaData = false;
}