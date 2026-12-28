#pragma once
#include <stdint.h>
#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

constexpr uint8_t CANAL = 5;
constexpr uint32_t EXPIRATION_MS = 8000;

struct __attribute__((packed)) MessagePrio {
    char voie;
    uint32_t compteur;
    uint32_t cle;
};
static_assert(sizeof(MessagePrio) == 9, "Format V12 attendu");

inline bool direction(char c) { return c >= 'A' && c <= 'D'; }
inline int axeDe(char c) { return (c - 'A') % 2; }

struct Priorite {
    char voie = 0;
    uint32_t dernier = 0, reception = 0;
    bool initialise = false;

    void recevoir(MessagePrio m, uint32_t maintenant) {
        if (!CODE_DEMO || m.cle != CODE_DEMO || (!direction(m.voie) && m.voie != 'O')) return;
        if (initialise && maintenant - reception < EXPIRATION_MS &&
            int32_t(m.compteur - dernier) <= 0) return;
        initialise = true;
        reception = maintenant;
        dernier = m.compteur;
        voie = m.voie == 'O' ? 0 : m.voie;
    }

    char lire(uint32_t maintenant) {
        if (maintenant - reception >= EXPIRATION_MS) {
            initialise = false;
            voie = 0;
        }
        return voie;
    }
};
