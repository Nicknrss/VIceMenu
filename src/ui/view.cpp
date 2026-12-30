#include "ui/view.h"

#include <algorithm>
#include <cmath>

namespace vicemenu {

namespace {

// Medidas em fração da altura da tela, com o tamanho em 100%.
constexpr float kWidth = 0.44f;
constexpr float kHeader = kWidth / 4.4f;  // a proporção da imagem do título, que já vem com os cantos redondos
constexpr float kRadius = kWidth * 0.036f;
constexpr float kBar = 0.046f;
constexpr float kRow = 0.0435f;
constexpr float kRowRadius = 0.0095f;
constexpr float kHelpLine = 0.0245f;
constexpr float kHints = 0.044f;
constexpr float kInset = 0.0095f;  // da borda do painel até a linha
constexpr float kPad = 0.013f;     // da borda da linha até o texto
constexpr float kLabel = 0.0215f;
constexpr float kSmall = 0.0178f;
constexpr int kHelpLines = 2;
constexpr int kMaxRows = 10;
constexpr float kTop = 0.045f;
constexpr float kBottomLimit = 0.735f;  // daqui para baixo fica o radar
constexpr float kSide = 0.028f;         // da largura

float approach(float value, float target, double dt, float speed, bool animated) {
    if (!animated) return target;
    value += (target - value) * static_cast<float>(1 - std::exp(-dt * speed));
    return std::fabs(target - value) < 0.004f ? target : value;
}

}  // namespace

void MenuView::draw(Canvas& canvas, Menu& menu, const Look& look, double dt) {
    shown_ = approach(shown_, menu.isOpen() ? 1.f : 0.f, dt, 18, look.animations);
    if (shown_ <= 0) {
        cursor_ = -1;
        box_ = {};
        return;
    }
    const Theme& theme = *look.theme;
    const float unit = std::round(canvas.height() * look.scale);
    auto px = [&](float part) { return std::round(unit * part); };
    const float line = std::max(1.f, px(0.0011f));

    // As linhas que cabem acima do radar, seja qual for o tamanho escolhido.
    const float footer = px(kHelpLine) * kHelpLines + px(kInset) * 2 + px(kHints);
    const float chrome = px(kHeader) + px(kBar) + px(kInset) + footer;
    const float top = std::round(canvas.height() * kTop);
    const int fits = static_cast<int>((canvas.height() * kBottomLimit - top - chrome) / px(kRow));
    const int rows = std::clamp(fits, 3, kMaxRows);
    menu.setVisibleRows(rows);
    const int count = static_cast<int>(menu.items().size());
    const int visible = std::min(rows, count);

    if (serial_ != menu.pageSerial()) {
        serial_ = menu.pageSerial();
        cursor_ = -1;
        entered_ = look.animations ? 0.f : 1.f;
    }
    entered_ = approach(entered_, 1, dt, 20, look.animations);
    const float target = static_cast<float>(menu.cursor() - menu.scroll());
    cursor_ = cursor_ < 0 ? target : approach(cursor_, target, dt, 26, look.animations);

    const float w = px(kWidth);
    const float side = std::round(canvas.width() * kSide);
    const float slide = std::round((1 - shown_) * px(0.03f)) * (look.rightSide ? 1 : -1);
    const float x = (look.rightSide ? canvas.width() - side - w : side) + slide;
    float y = top;
    box_ = {x, y, w, chrome + px(kRow) * visible};

    canvas.card(x, y, w, box_.h, px(kRadius), line, fade(theme.border, shown_), fade(theme.panelTop, shown_), fade(theme.panelEnd, shown_));
    if (!canvas.picture(Picture::Header, x, y, w, px(kHeader), shown_))
        canvas.textMid("VIceMenu", x + px(kInset) + px(kPad), y + px(kHeader) / 2, px(0.046f), fade(theme.text, shown_));
    y += px(kHeader);

    // Nome da página e, numa etiqueta, a posição na lista.
    const float left = x + px(kInset) + px(kPad), right = x + w - px(kInset) - px(kPad);
    const float middle = y + std::round(px(kBar) / 2);
    float titleRight = right;
    if (menu.cursor() >= 0) {
        const std::string where = std::to_string(menu.position()) + " / " + std::to_string(menu.selectableCount());
        const float tagWidth = std::ceil(canvas.textWidth(where, px(0.0155f)) + px(0.018f)), tagHeight = px(0.0245f);
        titleRight = std::round(right - tagWidth);
        canvas.round(titleRight, std::round(middle - tagHeight / 2), tagWidth, tagHeight, tagHeight / 2, fade(theme.surface, shown_));
        canvas.textMid(where, titleRight + tagWidth / 2, middle, px(0.0155f), fade(theme.muted, shown_), Align::Center);
    }
    canvas.textMid(fit(canvas, menu.title(), px(0.0245f), titleRight - left - px(kPad)), left, middle, px(0.0245f), fade(theme.accent2, shown_));
    y += px(kBar);

    // A lista
    const float listHeight = px(kRow) * visible;
    if (menu.cursor() >= 0) {
        const float gap = std::max(1.f, px(0.0014f));
        canvas.card(x + px(kInset), y + std::round(cursor_ * px(kRow)) + gap, w - px(kInset) * 2, px(kRow) - gap * 2, px(kRowRadius),
                    std::max(1.f, px(0.0014f)), fade(theme.selectedBorder, shown_), fade(theme.selectedTop, shown_), fade(theme.selectedEnd, shown_));
    }
    const float shift = std::round((1 - entered_) * px(0.012f));
    for (int i = 0; i < visible; i++) {
        // Com o destaque a caminho, o texto troca de cor na metade do percurso: no meio-termo, perderia contraste.
        const bool selected = menu.cursor() >= 0 && std::fabs(cursor_ - i) < 0.5f;
        drawRow(canvas, menu.items()[menu.scroll() + i], look, x + px(kInset) + shift, y + px(kRow) * i, w - px(kInset) * 2 - shift, px(kRow), selected);
    }
    if (count > visible) {
        const float bar = std::max(2.f, px(0.0032f));
        const float length = std::max(px(0.02f), std::round(listHeight * visible / count));
        const float at = std::round((listHeight - length) * menu.scroll() / (count - visible));
        canvas.round(x + w - std::round((px(kInset) + bar) / 2), y + at, bar, length, bar / 2, fade(theme.cool, shown_));
    }
    y += listHeight + px(kInset);
    drawFooter(canvas, menu, look, x, y, w, unit);
}

void MenuView::drawRow(Canvas& canvas, const Item& item, const Look& look, float x, float y, float w, float h, bool selected) {
    const Theme& theme = *look.theme;
    const float unit = std::round(canvas.height() * look.scale);
    auto px = [&](float part) { return std::round(unit * part); };
    const float show = shown_ * entered_;
    const float middle = y + h / 2;
    float left = x + px(kPad);
    const float right = x + w - px(kPad);

    if (item.kind == ItemKind::Header) {
        const float low = middle + px(0.003f);
        const std::string label = fit(canvas, item.label, px(0.0165f), right - left);
        canvas.textMid(label, left, low, px(0.0165f), fade(theme.cool, show));
        const float from = std::round(left + canvas.textWidth(label, px(0.0165f)) + px(0.010f));
        if (from < right) canvas.rect(from, std::round(low), right - from, std::max(1.f, px(0.001f)), fade(theme.line, show));
        return;
    }

    const Color ink = fade(selected ? theme.onSelected : theme.text, show);
    const Color quiet = fade(selected ? theme.onSelected : theme.muted, show);
    // Uma seleção clara (alto contraste) pede peças escuras por cima dela.
    const bool brightRow = selected && contrast(theme.selectedTop, 0x000000FF) > contrast(theme.selectedTop, 0xFFFFFFFF);
    const float line = std::max(1.f, px(0.0012f));
    float labelRight = right;

    if (item.kind == ItemKind::Toggle) {
        const float th = px(0.0235f), tw = px(0.0430f), gap = std::max(2.f, px(0.0032f)), knob = th - gap * 2;
        const float tx = std::round(right - tw), ty = std::round(middle - th / 2);
        if (item.isOn()) {
            canvas.round(tx, ty, tw, th, th / 2, brightRow ? ink : fade(theme.accent, show));
            canvas.round(tx + tw - gap - knob, ty + gap, knob, knob, knob / 2, fade(brightRow ? theme.accent : 0xFFFFFFFF, show));
        } else {
            canvas.round(tx, ty, tw, th, th / 2, brightRow ? ink : fade(theme.line, show));
            canvas.round(tx + gap, ty + gap, knob, knob, knob / 2, fade(brightRow ? theme.accent : theme.muted, show));
        }
        labelRight = tx - px(kPad);
    } else if (item.kind == ItemKind::Link) {
        const float size = px(0.0250f);
        if (item.icon != Picture::Count) {
            if (!brightRow) canvas.picture(item.icon, left, std::round(middle - size / 2), size, size, show * (selected ? 1.f : 0.8f));
            left += size + px(0.012f);
        }
        canvas.textMid("\xE2\x80\xBA", right, middle - px(0.002f), px(0.028f), quiet, Align::Right);
        labelRight = right - px(0.022f);
    } else if (item.kind == ItemKind::List) {
        // Um campo arredondado, como os do VIceStation. As setas só aparecem na linha escolhida.
        const float size = px(0.0190f), arrow = px(0.017f), inner = px(0.010f), height = px(0.0310f);
        const std::string value = fit(canvas, item.valueText(), size, (right - left) * 0.5f - (arrow + inner) * 2);
        const float width = std::ceil(canvas.textWidth(value, size) + inner * 2 + (selected ? arrow * 2 : 0));
        const float fx = std::round(right - width) + px(0.005f), fy = std::round(middle - height / 2);
        const Color fill = brightRow ? theme.onSelected : theme.surface;
        const Color onField = fade(brightRow ? theme.accent : theme.text, show);
        canvas.card(fx, fy, width, height, px(0.0075f), line, fade(selected && !brightRow ? theme.selectedBorder : theme.border, show), fade(fill, show), fade(fill, show));
        canvas.textMid(value, fx + width / 2, middle, size, onField, Align::Center);
        if (selected) {
            canvas.textMid("\xE2\x80\xB9", fx + inner, middle - px(0.0015f), px(0.024f), onField);
            canvas.textMid("\xE2\x80\xBA", fx + width - inner, middle - px(0.0015f), px(0.024f), onField, Align::Right);
        }
        labelRight = fx - px(kPad);
    } else if (item.kind == ItemKind::Number) {
        const std::string value = fit(canvas, item.valueText(), px(kLabel), (right - left) * 0.25f);
        const float valueWidth = std::max(canvas.textWidth(value, px(kLabel)), px(0.050f));
        canvas.textMid(value, right, middle, px(kLabel), quiet, Align::Right);
        const float track = px(0.095f), height = std::max(3.f, px(0.0052f)), knob = px(0.0145f);
        const float tx = std::round(right - valueWidth - px(0.010f) - track), ty = std::round(middle - height / 2);
        const float part = item.max > item.min ? static_cast<float>(std::clamp((item.number() - item.min) / (item.max - item.min), 0.0, 1.0)) : 0.f;
        const float filled = std::round((track - knob) * part);
        canvas.round(tx, ty, track, height, height / 2, fade(brightRow ? 0x8A6E12FF : theme.line, show));
        canvas.round(tx, ty, filled + knob / 2, height, height / 2, brightRow ? ink : fade(theme.accent, show));
        canvas.round(tx + filled, std::round(middle - knob / 2), knob, knob, knob / 2, brightRow ? ink : fade(selected ? 0xFFFFFFFF : theme.accent, show));
        labelRight = tx - px(kPad);
    } else if (item.kind == ItemKind::Info) {
        const std::string value = fit(canvas, item.valueText(), px(0.0190f), (right - left) * 0.5f);
        canvas.textMid(value, right, middle, px(0.0190f), quiet, Align::Right);
        labelRight = right - canvas.textWidth(value, px(0.0190f)) - px(kPad);
    }
    canvas.textMid(fit(canvas, item.label, px(kLabel), labelRight - left), left, middle, px(kLabel), ink);
}

void MenuView::drawFooter(Canvas& canvas, const Menu& menu, const Look& look, float x, float y, float w, float unit) {
    const Theme& theme = *look.theme;
    auto px = [&](float part) { return std::round(unit * part); };
    const float left = x + px(kInset) + px(kPad), width = w - (px(kInset) + px(kPad)) * 2;
    canvas.rect(left, y, width, std::max(1.f, px(0.001f)), fade(theme.line, shown_));

    const Item* item = menu.current();
    if (item && !item->help.empty()) {
        float line = y + px(kInset) + px(kHelpLine) / 2;
        for (const std::string& text : wrap(canvas, item->help, px(kSmall), width, kHelpLines)) {
            canvas.textMid(text, left, line, px(kSmall), fade(theme.muted, shown_ * entered_));
            line += px(kHelpLine);
        }
    }

    // Os botões, cada um na sua etiqueta.
    const float middle = y + px(kInset) + px(kHelpLine) * kHelpLines + std::round(px(kHints) / 2);
    const float height = px(0.0255f), size = px(0.0160f);
    float at = left;
    auto hint = [&](const char* key, const std::string& what) {
        const float cap = std::max(height, std::ceil(canvas.textWidth(key, size) + px(0.014f)));
        canvas.card(at, std::round(middle - height / 2), cap, height, look.pad ? height / 2 : px(0.0065f), std::max(1.f, px(0.001f)),
                    fade(theme.border, shown_), fade(theme.surface, shown_), fade(theme.surface, shown_));
        canvas.textMid(key, at + cap / 2, middle, size, fade(theme.text, shown_), Align::Center);
        at = std::round(at + cap + px(0.008f));
        canvas.textMid(what, at, middle, size, fade(theme.muted, shown_));
        at = std::round(at + canvas.textWidth(what, size) + px(0.018f));
    };
    const bool adjustable = item && (item->kind == ItemKind::List || item->kind == ItemKind::Number);
    if (adjustable) hint("\xE2\x80\xB9 \xE2\x80\xBA", look.change);
    else if (item && item->kind != ItemKind::Info) hint(look.pad ? "A" : "Enter", look.select);
    hint(look.pad ? "B" : "Backspace", menu.depth() > 1 ? look.back : look.close);
}

void Notices::push(NoticeKind kind, std::string text) {
    // O mesmo aviso de novo só renova o tempo.
    for (Notice& item : items_) {
        if (item.kind == kind && item.text == text) {
            item.age = std::min(item.age, 0.3);
            return;
        }
    }
    if (items_.size() >= 4) items_.pop_front();
    items_.push_back({kind, std::move(text)});
}

void Notices::draw(Canvas& canvas, const Look& look, double dt) {
    constexpr double kLife = 5.0, kOut = 0.3, kIn = 0.18;
    for (Notice& item : items_) item.age += dt;
    while (!items_.empty() && items_.front().age >= kLife) items_.pop_front();

    const Theme& theme = *look.theme;
    const float unit = std::round(canvas.height() * look.scale);
    auto px = [&](float part) { return std::round(unit * part); };
    const float w = px(0.40f), side = std::round(canvas.width() * kSide);
    // Do lado oposto ao do menu, para um não cobrir o outro.
    const float x = look.rightSide ? side : canvas.width() - side - w;
    float y = std::round(canvas.height() * kTop);
    for (const Notice& item : items_) {
        float show = 1;
        if (look.animations) show = static_cast<float>(std::clamp(std::min(item.age / kIn, (kLife - item.age) / kOut), 0.0, 1.0));
        // Um cartão com um ponto colorido, como o estado do sistema no VIceStation.
        const float dot = px(0.0095f), textLeft = px(kPad) * 1.3f + dot + px(0.011f);
        const std::vector<std::string> lines = wrap(canvas, item.text, px(kSmall), w - textLeft - px(kPad), 3);
        const float h = std::round(px(kHelpLine) * lines.size() + px(kPad) * 1.7f);
        const Color mark = item.kind == NoticeKind::Error ? theme.warning : item.kind == NoticeKind::Done ? theme.accent : theme.cool;
        canvas.card(x, y, w, h, px(0.012f), std::max(1.f, px(0.0011f)), fade(theme.border, show), fade(theme.panelTop, show), fade(theme.panelEnd, show));
        float line = y + h / 2 - px(kHelpLine) * (lines.size() - 1) / 2.f;
        canvas.round(x + std::round(px(kPad) * 1.3f), std::round(line - dot / 2), dot, dot, dot / 2, fade(mark, show));
        for (const std::string& text : lines) {
            canvas.textMid(text, x + textLeft, line, px(kSmall), fade(theme.text, show));
            line += px(kHelpLine);
        }
        y += std::round(h) + px(0.008f);
    }
}

}  // namespace vicemenu
