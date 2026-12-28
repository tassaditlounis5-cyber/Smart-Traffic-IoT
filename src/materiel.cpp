#include <Arduino.h>
#include "feux.h"

// Ordre des voies : Nord, Est, Sud, Ouest. LED : rouge, jaune, vert.
const int TRIG[] = {5, 4, 12, 15};
const int ECHO[] = {34, 35, 16, 18};
const int LED[4][3] = {{25,26,27}, {14,32,33}, {21,2,19}, {23,13,22}};

void afficher(const Feux& f) {
    for (const auto& voie : LED) {
        digitalWrite(voie[2], LOW);
        digitalWrite(voie[1], LOW);
    }
    for (const auto& voie : LED) digitalWrite(voie[0], HIGH);
    if (f.etat == ROUGE) return;
    for (int i = f.axe; i < 4; i += 2) {
        digitalWrite(LED[i][0], LOW);
        digitalWrite(LED[i][f.etat == VERT ? 2 : 1], HIGH);
    }
}

void initialiserMateriel() {
    for (int i = 0; i < 4; ++i) {
        for (int broche : LED[i]) pinMode(broche, OUTPUT);
        pinMode(TRIG[i], OUTPUT);
        digitalWrite(TRIG[i], LOW);
        pinMode(ECHO[i], INPUT);
    }
    afficher(Feux{});
}

static float mesurer(int i) {
    digitalWrite(TRIG[i], LOW);
    delayMicroseconds(5);
    digitalWrite(TRIG[i], HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG[i], LOW);
    return pulseIn(ECHO[i], HIGH, 30000UL) * 0.0343f / 2;
}

Trafic lireTrafic() {
    static bool presence[4] = {};
    static int absences[4] = {};
    static uint32_t dernier = micros() - 37500U;
    static int i = 0;
    uint32_t t = micros();
    if (t - dernier >= 37500U) {
        dernier = t;
        float cm = mesurer(i);
        if (cm >= 2 && cm < 30) {
            presence[i] = true;
            absences[i] = 0;
        } else if (absences[i] < 2 && ++absences[i] == 2) {
            presence[i] = false;
        }
        i = (i + 1) % 4;
    }
    Trafic trafic;
    trafic.occupees[0] = presence[0] + presence[2];
    trafic.occupees[1] = presence[1] + presence[3];
    return trafic;
}
