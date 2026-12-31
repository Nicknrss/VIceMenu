// O que o VIceMenu tem a mais que o menu do Bogdy: o guia do VIce Codex, a posição ao vivo e chegar mais alto no teleporte.
#pragma once
#include "menu.h"

namespace vice {

void carryOver();         // antes de tudo: o que a 0.5 guardou de outro jeito
void load();              // as opções daqui, no settings.ini com "vm." na frente
int buildCodex();
void addTeleportRows(ui::Menu& page);
void tick(double now);
void draw();
void stopSharing();       // apaga o live.json
float arriveAbove();      // metros acima da superfície, ao procurar o chão

}  // namespace vice
