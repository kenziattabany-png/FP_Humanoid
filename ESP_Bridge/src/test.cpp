
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <cstring>

// Konfigurasi

static const uint8_t macbridge[6] = {
    0x7C, 0x4F, 0xAD, 0xBB, 0xF0, 0x28
};

static const uint8_t macrobot[6] = {
    0x10, 0x06, 0x1C, 0x87, 0x2F, 0x80
};

static constexpr uint8_t channel = 1;
static constexpr int makspay = 250;
static constexpr unsigned long batasWaktu = 30000;


struct PaketBalasan {
    uint8_t data[makspay];
    int panjang;
};

static QueueHandle_t antreanBalasan = nullptr;

static char bufferPerintah[makspay + 1];
static int panjangPerintah = 0;
static bool buangBaris = false;

static bool menungguBalasan = false;
static unsigned long waktuMulai = 0;
static volatile bool gagalKirim = false;




void terimaData(const uint8_t *alamat, const uint8_t *dataMasuk, int panjang) {
    if (alamat == nullptr || dataMasuk == nullptr ||
        memcmp(alamat, macrobot, 6) != 0 ||
        panjang <= 0 || panjang > makspay) {
        return;
    }

    PaketBalasan paket{};
    memcpy(paket.data, dataMasuk, panjang);
    paket.panjang = panjang;

    xQueueSend(antreanBalasan, &paket, 0);
}



void statusKirim(const uint8_t *alamat, esp_now_send_status_t status) {
    if (status != ESP_NOW_SEND_SUCCESS) {
        gagalKirim = true;
    }
}


void kirimPerintah() {
    if (panjangPerintah == 0) {
        return;
    }

    bufferPerintah[panjangPerintah] = '\0';

    if (menungguBalasan) {
        Serial.println("ERROR:BUSY");
        panjangPerintah = 0;
        return;
    }

    menungguBalasan = true;
    gagalKirim = false;
    waktuMulai = millis();

    esp_err_t hasil = esp_now_send(
        macrobot,
        reinterpret_cast<const uint8_t *>(bufferPerintah),
        panjangPerintah
    );

    if (hasil != ESP_OK) {
        menungguBalasan = false;
        Serial.println("ERROR:SEND");
    }

    panjangPerintah = 0;
}


void bacaSerial() {
    while (Serial.available() > 0) {
        char karakter = static_cast<char>(Serial.read());

        if (karakter == '\n' || karakter == '\r') {
            if (buangBaris) {
                buangBaris = false;
                panjangPerintah = 0;
                continue;
            }

            kirimPerintah();
            continue;
        }

        if (buangBaris) {
            continue;
        }

        if (panjangPerintah < makspay) {
            bufferPerintah[panjangPerintah++] = karakter;
        } else {
            panjangPerintah = 0;
            buangBaris = true;
            Serial.println("ERROR:TOO_LONG");
        }
    }
}


void bacaBalasan() {
    PaketBalasan paket{};

    while (xQueueReceive(antreanBalasan, &paket, 0) == pdTRUE) {
        if (!menungguBalasan) {
            continue;
        }

        int panjang = paket.panjang;

        while (panjang > 0 && paket.data[panjang - 1] == '\0') {
            panjang--;
        }

        Serial.write(paket.data, panjang);
        Serial.println();

        menungguBalasan = false;
    }
}


// Menampilkan error lalu melakukan restart

void tanganiGagal(const char *pesan) {
    Serial.println(pesan);
    delay(1000);
}


void setup() {
    Serial.begin(115200);

    antreanBalasan = xQueueCreate(4, sizeof(PaketBalasan));

    if (antreanBalasan == nullptr) {
        tanganiGagal("ERROR:QUEUE");
    }

    WiFi.mode(WIFI_STA);

    if (esp_wifi_set_mac(WIFI_IF_STA, macbridge) != ESP_OK) {
        tanganiGagal("ERROR:MAC");
    }

    esp_wifi_set_promiscuous(true);

    esp_err_t hasilKanal = esp_wifi_set_channel(
        channel,
        WIFI_SECOND_CHAN_NONE
    );

    esp_wifi_set_promiscuous(false);

    if (hasilKanal != ESP_OK) {
        tanganiGagal("ERROR:CHANNEL");
    }

    if (esp_now_init() != ESP_OK) {
        tanganiGagal("ERROR:ESPNOW_INIT");
    }

    if (esp_now_register_recv_cb(terimaData) != ESP_OK) {
        tanganiGagal("ERROR:RECV_CB");
    }

    if (esp_now_register_send_cb(statusKirim) != ESP_OK) {
        tanganiGagal("ERROR:SEND_CB");
    }

    esp_now_peer_info_t perangkat{};

    memcpy(perangkat.peer_addr, macrobot, 6);
    perangkat.channel = channel;
    perangkat.ifidx = WIFI_IF_STA;
    perangkat.encrypt = false;

    if (esp_now_add_peer(&perangkat) != ESP_OK) {
        tanganiGagal("ERROR:PEER");
    }

    Serial.println("BRIDGE_READY");
}



//main
void loop() {
    bacaSerial();
    bacaBalasan();

    if (menungguBalasan && gagalKirim) {
        menungguBalasan = false;
        Serial.println("ERROR:NOT_DELIVERED");
    }

    if (menungguBalasan &&
        millis() - waktuMulai >= batasWaktu) {
        menungguBalasan = false;
        Serial.println("ERROR:TIMEOUT");
    }

    delay(1);
}
