#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <PubSubClient.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "feux.h"

struct Telemetrie { char json[256]; };
static QueueHandle_t file = nullptr;

// Les tentatives de connexion ont lieu dans une tâche distincte.
static bool wifiPret() {
    static uint32_t essai = 0;
    static bool premier = true, enCours = false, connecte = false;
    uint32_t t = millis();
    if (WiFi.status() == WL_CONNECTED) {
        enCours = false;
        connecte = true;
        if (WiFi.channel() == CANAL) return true;
        essai = t;
    }
    if (connecte || (enCours && t - essai >= 15000)) {
        connecte = enCours = false;
        WiFi.disconnect(false, false);
        vTaskDelay(pdMS_TO_TICKS(100));
        esp_wifi_set_channel(CANAL, WIFI_SECOND_CHAN_NONE);
    }
    if (premier || t - essai >= 30000) {
        premier = false;
        enCours = true;
        essai = t;
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD, CANAL);
    }
    return false;
}

static void reseau(void*) {
    WiFiClient client;
    PubSubClient mqtt(client);
    mqtt.setServer("mqtt.thingsboard.cloud", 1883);
    mqtt.setBufferSize(512);
    mqtt.setSocketTimeout(2);
    String id = String("Carrefour-") + String((uint32_t)ESP.getEfuseMac(), HEX);
    uint32_t dernier = 0;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(100));
        if (!wifiPret()) {
            if (mqtt.connected()) mqtt.disconnect();
            continue;
        }
        if (!mqtt.connected() && millis() - dernier >= 5000) {
            dernier = millis();
            mqtt.connect(id.c_str(), TB_TOKEN, nullptr);
        }
        Telemetrie mesure;
        if (mqtt.loop() && xQueueReceive(file, &mesure, 0) == pdTRUE)
            if (!mqtt.publish("v1/devices/me/telemetry", mesure.json))
                Serial.println("Échec publication MQTT");
    }
}

void lancerReseau() {
    if (!WIFI_SSID[0] || !TB_TOKEN[0]) return;
    file = xQueueCreate(1, sizeof(Telemetrie));
    if (!file) { Serial.println("File indisponible"); return; }
    if (xTaskCreate(reseau, "Reseau", 8192, nullptr, 1, nullptr) != pdPASS) {
        vQueueDelete(file);
        file = nullptr;
        Serial.println("Tâche réseau indisponible");
    }
}

void publier(const Feux& f, const Trafic& trafic, char priorite, uint32_t t) {
    static uint32_t dernier = 0;
    if (t - dernier < 2000) return;
    dernier = t;
    const char* etats[] = {"VERT", "JAUNE", "TOUT ROUGE"};
    Telemetrie mesure = {};
    snprintf(mesure.json, sizeof mesure.json,
        R"({"phase":"%s","etat":"%s","priorite":"%c","vehiculesNS":%d,"vehiculesEO":%d,"attenteNS":%lu,"attenteEO":%lu})",
        f.axe == 0 ? "NORD-SUD" : "EST-OUEST", etats[f.etat], priorite ? priorite : '-',
        trafic.occupees[0], trafic.occupees[1],
        (unsigned long)(f.attente(0,t)/1000), (unsigned long)(f.attente(1,t)/1000));
    Serial.println(mesure.json);
    if (file) xQueueOverwrite(file, &mesure);
}
