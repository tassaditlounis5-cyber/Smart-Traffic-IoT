#include "feux.h"

constexpr uint32_t VERT_MIN = 6000, VERT_MAX = 20000, ATTENTE_MAX = 25000;
constexpr uint32_t VERT_PRIO_MIN = 2000, VIDE_MAX = 3000;
constexpr uint32_t DUREE_JAUNE = 3000, TOUT_ROUGE = 1000;

void Feux::transition(Etat suivant, uint32_t t) {
    etat = suivant;
    debut = t;
    vide = false;
    if (etat == VERT) attend[axe] = false;
}

void Feux::actualiser(uint32_t t, const Trafic& trafic, char priorite) {
    for (int a = 0; a < 2; ++a) {
        bool demande = trafic.occupees[a] && !(etat == VERT && axe == a);
        if (demande && !attend[a]) depuis[a] = t;
        attend[a] = demande;
    }

    int autre = 1 - axe;
    uint32_t duree = t - debut;
    if (etat == JAUNE) {
        if (duree >= DUREE_JAUNE) transition(ROUGE, t);
        return;
    }
    if (etat == ROUGE) {
        if (duree >= TOUT_ROUGE) {
            axe = priorite ? axeDe(priorite) : autre;
            transition(VERT, t);
        }
        return;
    }

    if (!trafic.occupees[axe] && !vide) depuisVide = t;
    vide = !trafic.occupees[axe];
    if (priorite) {
        if (axeDe(priorite) != axe && duree >= VERT_PRIO_MIN) transition(JAUNE, t);
        return;
    }

    bool limite = duree >= VERT_MAX || attente(autre, t) >= ATTENTE_MAX;
    bool libre = vide && t - depuisVide >= VIDE_MAX;
    if (duree >= VERT_MIN && trafic.occupees[autre] && (limite || libre))
        transition(JAUNE, t);
}
