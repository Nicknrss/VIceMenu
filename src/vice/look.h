// O visual do VIceMenu por cima do menu do Bogdy: só desenha. Navegação, páginas e funções são as dele (src/menu).
#pragma once
#include <string>
#include <vector>

#include "core.h"

namespace vicelook {

struct Hint { std::string key, what; };

struct Row {
    const ui::Item* item;
    std::string value;
    float part;        // 0 a 1, nos números
    bool isNew;
    int picture;       // vicemenu::Picture; -1: sem ícone
};

struct Frame {
    std::string title, filter, help, empty;
    std::vector<Row> rows;       // só as visíveis
    int selected = 0, top = 0, count = 0;
    float highlight = 0;         // linha em que o destaque está, contada da primeira visível
    float shown = 1;             // de 0, fechado, a 1
    bool icons = false;          // esta página tem ícones: quem não tem fica alinhado
    std::vector<Hint> hints;
    bool typing = false;
    std::string prompt, typed, typingHelp;
};

constexpr int kRows = 8;
constexpr float kX = 0.028f, kY = 0.045f, kWidth = 0.2475f;  // frações da tela, como em ui::Settings

void draw(const Frame& frame);
int pictureFor(const std::string& pageImage);

struct Note { std::string text; float shown; };
void drawNotes(const std::vector<Note>& notes);

}  // namespace vicelook
