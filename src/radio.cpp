#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_arduino_version.h>
#include "feux.h"

static Priorite priorite;
static portMUX_TYPE verrou = portMUX_INITIALIZER_UNLOCKED;

#if ESP_ARDUINO_VERSION_MAJOR >= 3
void reception(const esp_now_recv_info_t*, const uint8_t* data, int taille) {
#else
void reception(const uint8_t*, const uint8_t* data, int taille) {
#endif
    if (!data || taille != sizeof(MessagePrio)) return;
    MessagePrio message;
    memcpy(&message, data, sizeof message);
    portENTER_CRITICAL(&verrou);
    priorite.recevoir(message, millis());
    portEXIT_CRITICAL(&verrou);
}

char lirePriorite() {
    portENTER_CRITICAL(&verrou);
    char voie = priorite.lire(millis());
    portEXIT_CRITICAL(&verrou);
    return voie;
}

bool initialiserRadio() {
    if (!WiFi.mode(WIFI_STA)) return false;
    WiFi.setAutoReconnect(false);
    WiFi.setSleep(false);
    WiFi.disconnect(false, false);
    delay(100);
    if (esp_wifi_set_channel(CANAL, WIFI_SECOND_CHAN_NONE) != ESP_OK) return false;
    if (!CODE_DEMO) Serial.println("Priorité désactivée. Configurer CODE_DEMO.");
    return esp_now_init() == ESP_OK && esp_now_register_recv_cb(reception) == ESP_OK;
}
