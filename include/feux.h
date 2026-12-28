#pragma once
#include "protocole.h"

enum Etat { VERT, JAUNE, ROUGE };
struct Trafic {
    int occupees[2] = {};
};

struct Feux {
    int axe = 0;  // 0 Nord-Sud, 1 Est-Ouest
    Etat etat = ROUGE;
    uint32_t debut = 0, depuisVide = 0, depuis[2] = {};
    bool vide = false, attend[2] = {};

    uint32_t attente(int a, uint32_t t) const { return attend[a] ? t - depuis[a] : 0; }
    void transition(Etat suivant, uint32_t t);
    void actualiser(uint32_t t, const Trafic& trafic, char priorite);
};

void initialiserMateriel();
Trafic lireTrafic();
void afficher(const Feux& f);
bool initialiserRadio();
char lirePriorite();
void lancerReseau();
void publier(const Feux& f, const Trafic& trafic, char priorite, uint32_t t);
