#include "app/window_view.h"

#include <algorithm>
#include <cmath>

#include "core/version.h"
#include "i18n/texts.h"
#include "input/shortcut.h"
#include "ui/text_metrics.h"

namespace vicemenu {

namespace {

// Medidas a 96 DPI.
constexpr float kHeaderHeight = kWindowWidth / 4.4f;
constexpr float kPad = 24, kRowHeight = 68, kListTop = kHeaderHeight + 44;
constexpr float kButtonTop = 484, kButtonHeight = 44, kButtonWidth = 200;
constexpr float kSwitchWidth = 48, kSwitchHeight = 26;
constexpr float kCardRadius = 11;
constexpr float kForgetSize = 32;

Box rowBox(int visible) { return {kPad, kListTop + kRowHeight * visible, kWindowWidth - kPad * 2, kRowHeight - 8}; }
Box forgetBox(const Box& row) { return {row.x + row.w - 10 - kForgetSize, row.y + (row.h - kForgetSize) / 2, kForgetSize, kForgetSize}; }
Box switchBox(const Box& row) { return {forgetBox(row).x - 12 - kSwitchWidth, row.y + (row.h - kSwitchHeight) / 2, kSwitchWidth, kSwitchHeight}; }
constexpr Box kAdd{kPad, kButtonTop, kButtonWidth, kButtonHeight};

bool inside(const Box& box, float x, float y) { return x >= box.x && x < box.x + box.w && y >= box.y && y < box.y + box.h; }

std::string stateText(const PortRow& row) {
    switch (row.state) {
        case PortState::On:
            return fillIn(tr("exe.on", "On. In the game, open it with {0} or {1}."), menuKeyName(defaultMenuKey(row.port.exe)), row.pad);
        case PortState::Outdated: return tr("exe.outdated", "On, with another version. Click to update.");
        case PortState::Managed: return tr("exe.managed", "VIceStation takes care of the menu here.");
        case PortState::Missing: return tr("exe.missing", "This folder is no longer there.");
        default: return tr("exe.off", "Off");
    }
}

}  // namespace

void drawWindow(Canvas& canvas, const WindowState& state, Hit hover, float s) {
    const Theme& t = themes().front();
    auto snap = [&](const Box& b) { return Box{std::round(b.x * s), std::round(b.y * s), std::round(b.w * s), std::round(b.h * s)}; };
    auto round = [&](const Box& box, float radius, Color color) {
        const Box b = snap(box);
        canvas.round(b.x, b.y, b.w, b.h, radius * s, color);
    };
    auto card = [&](const Box& box, float radius, float line, Color border, Color top, Color bottom) {
        const Box b = snap(box);
        canvas.card(b.x, b.y, b.w, b.h, radius * s, std::max(1.f, std::round(line * s)), border, top, bottom);
    };
    auto text = [&](const std::string& what, float x, float middle, float size, Color color, float width, Align align = Align::Left) {
        canvas.textMid(fit(canvas, what, size * s, width * s), x * s, middle * s, size * s, color, align);
    };

    canvas.gradientDown(0, 0, kWindowWidth * s, kWindowHeight * s, t.panelTop | 0xFF, t.panelEnd | 0xFF);
    // A faixa tem os cantos redondos do painel do jogo; aqui ela encosta na borda da janela.
    canvas.rect(0, 0, kWindowWidth * s, std::round(kHeaderHeight * s / 2), t.headerFill);
    if (!canvas.picture(Picture::Header, 0, 0, kWindowWidth * s, std::round(kHeaderHeight * s), 1))
        text("VIceMenu", kPad, kHeaderHeight / 2, 48, t.text, kWindowWidth);
    text(tr("exe.title", "Where do you want to use VIceMenu?"), kPad, kHeaderHeight + 22, 16, t.accent2, kWindowWidth - kPad * 2);

    const int count = static_cast<int>(state.ports.size());
    if (!count) {
        float y = kListTop + 40;
        for (const std::string& line : wrap(canvas, tr("exe.empty", "Add the folder of the port you play on, the one with its .exe or its \"bin\" folder. Then turn the menu on and open the game as usual."),
                                            16 * s, (kWindowWidth - kPad * 2) * s, 4)) {
            text(line, kPad, y, 16, t.muted, kWindowWidth);
            y += 25;
        }
    }
    for (int i = 0; i < kVisiblePorts && state.scroll + i < count; i++) {
        const int index = state.scroll + i;
        const PortRow& row = state.ports[index];
        const Box box = rowBox(i), toggle = switchBox(box), forget = forgetBox(box);
        const bool on = row.state == PortState::On || row.state == PortState::Outdated;
        const bool usable = row.state != PortState::Managed && row.state != PortState::Missing;
        const bool hot = hover.index == index;
        const bool focused = state.showFocus && state.focus == index;
        const Color fill = blend(t.panelTop | 0xFF, t.surface, hot ? 0.95f : 0.55f);
        card(box, kCardRadius, focused ? 2.f : 1.f, focused ? t.cool : on ? t.selectedBorder : t.border, on ? t.selectedTop : fill, on ? t.selectedEnd : fill);
        const Color quiet = on ? t.text : t.muted;

        const float width = toggle.x - box.x - 32;
        const float nameWidth = std::min(canvas.textWidth(row.port.name, 17 * s) / s, width);
        text(row.port.name, box.x + 18, box.y + 20, 17, t.text, width);
        if (width - nameWidth > 70)
            text(narrow(row.port.root.wstring()), box.x + 28 + nameWidth, box.y + 21, 12, quiet, width - nameWidth - 10);
        text(stateText(row), box.x + 18, box.y + 42, 13.5f, row.state == PortState::Outdated || row.state == PortState::Missing ? t.warning : quiet, width);

        if (usable) {
            const float gap = 4, knob = kSwitchHeight - gap * 2;
            if (hot && hover.kind == Hit::Switch) round({toggle.x - 2, toggle.y - 2, toggle.w + 4, toggle.h + 4}, kSwitchHeight, t.text);
            round(toggle, kSwitchHeight / 2, on ? t.accent : t.line);
            round({on ? toggle.x + toggle.w - gap - knob : toggle.x + gap, toggle.y + gap, knob, knob}, knob / 2, on ? 0xFFFFFFFF : t.muted);
        }
        const bool hotForget = hot && hover.kind == Hit::Forget;
        if (hotForget) round(forget, 8, t.line);
        canvas.textMid("\xC3\x97", (forget.x + forget.w / 2) * s, (forget.y + forget.h / 2 - 1) * s, 22 * s, hotForget ? 0xFFFFFFFF : quiet, Align::Center);
    }
    if (count > kVisiblePorts) {
        const float track = kRowHeight * kVisiblePorts - 8, length = track * kVisiblePorts / count;
        round({kWindowWidth - 13, kListTop + (track - length) * state.scroll / (count - kVisiblePorts), 4, length}, 2, t.cool);
    }

    if (!state.message.empty()) {
        float y = kListTop + kRowHeight * kVisiblePorts - (state.message.size() > 80 ? 1.f : -8.f);
        const Color color = state.messageKind == NoticeKind::Error ? t.warning : t.cool;
        for (const std::string& line : wrap(canvas, state.message, 13.5f * s, (kWindowWidth - kPad * 2) * s, 2)) {
            text(line, kPad, y, 13.5f, color, kWindowWidth);
            y += 19;
        }
    }
    const bool addHot = hover.kind == Hit::Add || (state.showFocus && state.focus == count);
    card(kAdd, 10, 2, addHot ? 0xFFFFFFFF : t.accent, blend(t.accent, 0xFFFFFFFF, 0.12f), t.accent);
    text(tr("exe.add", "Add a port"), kAdd.x + kAdd.w / 2, kAdd.y + kAdd.h / 2, 16, t.onAccent, kAdd.w - 20, Align::Center);
    text("v" VICEMENU_VERSION "  ·  Nicknrss", kWindowWidth - kPad, kAdd.y + kAdd.h / 2, 13, t.muted, 300, Align::Right);
}

Hit hitTest(const WindowState& state, float x, float y, float scale) {
    x /= scale;
    y /= scale;
    if (inside(kAdd, x, y)) return {Hit::Add, -1};
    for (int i = 0; i < kVisiblePorts; i++) {
        const int index = state.scroll + i;
        if (index >= static_cast<int>(state.ports.size())) break;
        const Box row = rowBox(i);
        if (!inside(row, x, y)) continue;
        // A linha inteira liga e desliga; só o × é à parte.
        return {inside(forgetBox(row), x, y) ? Hit::Forget : Hit::Switch, index};
    }
    return {};
}

}  // namespace vicemenu
