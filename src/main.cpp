#include <Arduino.h>
#include "feux.h"

Feux feux;

void setup() {
    Serial.begin(115200);
    initialiserMateriel();
    if (initialiserRadio()) lancerReseau();
    else Serial.println("Radio indisponible. Mode automatique seul.");
    delay(1000);
    char priorite = lirePriorite();
    feux.axe = priorite ? axeDe(priorite) : 0;
    feux.transition(VERT, millis());
    afficher(feux);
}

void loop() {
    Trafic trafic = lireTrafic();
    char priorite = lirePriorite();
    uint32_t t = millis();
    Etat avant = feux.etat;
    feux.actualiser(t, trafic, priorite);
    if (avant != feux.etat) afficher(feux);
    publier(feux, trafic, priorite, t);
    delay(1);
}
