// O que aparece na tela com o menu fechado: velocímetro, mira, painel de informações e marcadores.
#pragma once
#include "config/cheats.h"
#include "ui/view.h"

namespace vicemenu {

class Overlay {
public:
    void draw(Canvas& canvas, const Cheats& want, const Look& look, double dt);

private:
    void guide(Canvas& canvas, int kind, const Look& look);
    void radar(Canvas& canvas, const Look& look);
    void marks(Canvas& canvas, int kind, const Look& look);
    double fps_ = 0;
};

}  // namespace vicemenu
