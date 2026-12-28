#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <ctype.h>
#include "protocole.h"

const uint8_t diffusion[] = {255, 255, 255, 255, 255, 255};
char active = 0;
uint32_t compteur = 0, dernierEnvoi = 0;
bool pret = false;

bool initialiser() {
    if (!CODE_DEMO || !WiFi.mode(WIFI_STA)) return false;
    if (esp_wifi_set_channel(CANAL, WIFI_SECOND_CHAN_NONE) != ESP_OK) return false;
    if (esp_now_init() != ESP_OK) return false;
    esp_now_peer_info_t pair = {};
    memcpy(pair.peer_addr, diffusion, sizeof diffusion);
    pair.channel = CANAL;
    return esp_now_add_peer(&pair) == ESP_OK;
}

void envoyer(char voie) {
    MessagePrio message{voie, ++compteur, CODE_DEMO};
    dernierEnvoi = millis();  // Pas de répétition immédiate après une commande.
    auto statut = esp_now_send(diffusion, reinterpret_cast<const uint8_t*>(&message), sizeof message);
    Serial.printf("%c : %s\n", voie, statut == ESP_OK ? "envoi demandé" : "erreur locale");
}

void setup() {
    Serial.begin(115200);
    pret = initialiser();
    Serial.println(pret ? "A Nord | B Est | C Sud | D Ouest | O Arrêt"
                        : "Émetteur indisponible. Vérifier CODE_DEMO et ESP-NOW.");
}

void loop() {
    if (!pret) { delay(100); return; }
    if (Serial.available()) {
        char c = toupper(Serial.read());
        if (direction(c) || c == 'O') {
            active = c == 'O' ? 0 : c;
            envoyer(c);
        }
    }
    if (active && millis() - dernierEnvoi >= 1000) envoyer(active);
    delay(1);
}
