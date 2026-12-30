#pragma once
#include <string>
#include <string_view>
#include <vector>

#include "ui/canvas.h"

namespace vicemenu {

struct Theme {
    const char* id;
    Color panelTop, panelEnd;      // fundo, de cima para baixo
    Color border;                  // contorno do painel e dos cartões
    Color surface;                 // cartões, campos e botões do rodapé, sobre o fundo
    Color selectedTop, selectedEnd, selectedBorder, onSelected;  // linha escolhida e o texto dela
    Color accent, onAccent;        // chave ligada, botão principal
    Color accent2;                 // nome da página e valores
    Color cool;                    // detalhe frio, usado pouco
    Color text, muted;
    Color line;                    // divisórias e trilho desligado
    Color warning;
    Color headerFill;              // a cor do alto da faixa do título
};

const std::vector<Theme>& themes();
// Um tema desconhecido vira o primeiro.
int themeIndex(std::string_view id);

}  // namespace vicemenu
