#include <cassert>
#include <cstdio>
#include "feux.h"

int main() {
    Trafic trafic;
    Feux f;
    f.transition(VERT, 0);
    f.actualiser(30000, trafic, 0);
    assert(f.etat == VERT); // sans demande, le vert se prolonge

    trafic.occupees[1] = 1;
    f.transition(VERT, 0);
    f.actualiser(0, trafic, 0);
    f.actualiser(5999, trafic, 0);
    assert(f.etat == VERT);
    f.actualiser(6000, trafic, 0);
    assert(f.etat == JAUNE);
    f.actualiser(8999, trafic, 'B');
    assert(f.etat == JAUNE);
    f.actualiser(9000, trafic, 'B');
    assert(f.etat == ROUGE);
    f.actualiser(9999, trafic, 'D');
    assert(f.etat == ROUGE);
    f.actualiser(10000, trafic, 'D');
    assert(f.axe == 1 && f.etat == VERT && !f.attend[1]);

    trafic.occupees[0] = 1;
    f.actualiser(11999, trafic, 'C');
    assert(f.etat == VERT);
    f.actualiser(12000, trafic, 'C');
    assert(f.etat == JAUNE);
    f.actualiser(15000, trafic, 'C');
    f.actualiser(16000, trafic, 'A');
    assert(f.axe == 0 && f.etat == VERT);
    f.actualiser(40000, trafic, 'A');
    assert(f.etat == VERT);
    f.actualiser(40001, trafic, 0);
    assert(f.etat == JAUNE);

    Feux g;
    g.transition(VERT, 0);
    g.actualiser(19999, trafic, 0);
    assert(g.etat == VERT);
    g.actualiser(20000, trafic, 0);
    assert(g.etat == JAUNE);

    Priorite p;
    p.recevoir({'B', 1, CODE_DEMO}, 100);
    if (!CODE_DEMO) {
        assert(!p.lire(101));
        puts("OK : logique des feux et radio desactivee");
        return 0;
    }
    p.recevoir({'C', 1, CODE_DEMO}, 101);
    p.recevoir({'X', 2, CODE_DEMO}, 102);
    p.recevoir({'D', 3, 0}, 103);
    assert(p.lire(8099) == 'B');
    assert(!p.lire(8100));
    p.recevoir({'D', 1, CODE_DEMO}, 8101);
    assert(p.lire(8102) == 'D');
    p.recevoir({'O', 2, CODE_DEMO}, 8103);
    assert(!p.lire(8104));
    puts("OK : feux, priorite, doublon, expiration, annulation");
}
