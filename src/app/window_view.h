// O conteúdo da janela do VIceMenu.exe. Desenha num Canvas, como o menu, e diz o que há sob o ponteiro.
#pragma once
#include <string>
#include <vector>

#include "app/install.h"
#include "ui/theme.h"
#include "ui/canvas.h"

namespace vicemenu {

struct Box { float x = 0, y = 0, w = 0, h = 0; };
enum class NoticeKind { Info, Done, Error };

struct PortRow {
    Port port;
    PortState state = PortState::Off;
    std::string pad;
};

struct WindowState {
    std::vector<PortRow> ports;
    int focus = 0;       // linha do teclado; ports.size() é o botão Adicionar
    int scroll = 0;
    bool showFocus = false;
    std::string message;
    NoticeKind messageKind = NoticeKind::Info;
};

struct Hit {
    enum Kind { None, Switch, Forget, Add } kind = None;
    int index = -1;
    bool operator==(const Hit& o) const { return kind == o.kind && index == o.index; }
};

constexpr int kWindowWidth = 640, kWindowHeight = 560;
constexpr int kVisiblePorts = 4;

// `scale`: 1 a 96 DPI.
void drawWindow(Canvas& canvas, const WindowState& state, Hit hover, float scale);
Hit hitTest(const WindowState& state, float x, float y, float scale);

}  // namespace vicemenu
