// Desenho do menu e dos avisos, com as animações.
#pragma once
#include <deque>
#include <string>

#include "ui/canvas.h"
#include "ui/menu.h"
#include "ui/theme.h"

namespace vicemenu {

struct Look {
    const Theme* theme = &themes().front();
    float scale = 1;
    bool rightSide = false;
    bool animations = true;
    // Rodapé
    std::string select, change, back, close;
    bool pad = false;
};

struct Box { float x = 0, y = 0, w = 0, h = 0; };

class MenuView {
public:
    // Chamar todo quadro, com o menu aberto ou fechado: ao fechar, ele ainda some aos poucos.
    void draw(Canvas& canvas, Menu& menu, const Look& look, double dt);
    Box bounds() const { return box_; }

private:
    void drawRow(Canvas& canvas, const Item& item, const Look& look, float x, float y, float w, float h, bool selected);
    void drawFooter(Canvas& canvas, const Menu& menu, const Look& look, float x, float y, float w, float unit);

    Box box_;
    float shown_ = 0;     // 0 fechado, 1 aberto
    float cursor_ = -1;   // linha em que o destaque está, em movimento
    float entered_ = 1;   // entrada do conteúdo de uma página nova
    unsigned serial_ = 0;
};

enum class NoticeKind { Info, Done, Error };

class Notices {
public:
    void push(NoticeKind kind, std::string text);
    void draw(Canvas& canvas, const Look& look, double dt);
    size_t count() const { return items_.size(); }

private:
    struct Notice { NoticeKind kind; std::string text; double age = 0; };
    std::deque<Notice> items_;
};

}  // namespace vicemenu
