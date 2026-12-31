#include "vice/look.h"

#include <algorithm>
#include <cmath>

#include "core/hook.h"
#include "ui/theme.h"

namespace vicelook {

namespace {

using namespace vicemenu;

// Medidas em fração da largura do painel, que vale 0,44.
constexpr float kPanel = 0.44f, kHeader = kPanel / 4.4f, kRadius = kPanel * 0.036f;
constexpr float kBar = 0.046f, kRow = 0.0435f, kHelpLine = 0.0245f, kHints = 0.044f;
constexpr float kInset = 0.0095f, kPad = 0.013f, kLabel = 0.0215f, kSmall = 0.0178f;

HookCanvas& canvas() {
    static HookCanvas* const made = new HookCanvas(util::dataDir());  // fica: soltar o DirectWrite ao descarregar pode travar
    return *made;
}

struct Pen {
    HookCanvas& c;
    const Theme& theme;
    float unit, shown;
    float px(float part) const { return std::round(unit * part); }
    float line() const { return std::max(1.f, px(0.0012f)); }
    Color ink(Color color) const { return fade(color, shown); }
};

// Uma etiqueta pequena; devolve onde ela começa.
float tag(const Pen& p, const std::string& text, float right, float middle, Color color) {
    const float size = p.px(0.0145f), h = p.px(0.0225f), w = std::ceil(p.c.textWidth(text, size) + p.px(0.016f));
    p.c.round(right - w, std::round(middle - h / 2), w, h, h / 2, p.ink(fade(color, 0.22f)));
    p.c.textMid(text, right - w / 2, middle, size, p.ink(color), Align::Center);
    return right - w;
}

void drawRow(const Pen& p, const Row& row, bool icons, float x, float y, float w, bool selected) {
    const Theme& t = p.theme;
    const ui::Item& item = *row.item;
    const float middle = y + p.px(kRow) / 2, right = x + w - p.px(kPad);
    float left = x + p.px(kPad), end = right;
    const bool off = item.badge == ui::Badge::NA;
    const Color label = p.ink(selected ? t.onSelected : off ? t.muted : t.text), quiet = p.ink(selected ? t.onSelected : t.muted);

    if (icons) {
        const float size = p.px(0.025f);
        if (row.picture >= 0) p.c.picture(static_cast<Picture>(row.picture), left, std::round(middle - size / 2), size, size, p.shown * (selected ? 1.f : 0.8f));
        else p.c.round(left + size / 2 - p.px(0.0035f), middle - p.px(0.0035f), p.px(0.007f), p.px(0.007f), p.px(0.0035f), p.ink(t.accent2));
        left += size + p.px(0.012f);
    }
    if (off) {
        end = tag(p, i18n::tr("N/A"), right, middle, selected ? t.onSelected : t.muted) - p.px(kPad);
    } else if (item.type == ui::Type::Toggle) {
        const bool on = item.b && *item.b;
        const float h = p.px(0.0235f), tw = p.px(0.043f), gap = std::max(2.f, p.px(0.0032f)), knob = h - gap * 2;
        const float tx = std::round(right - tw), ty = std::round(middle - h / 2);
        p.c.round(tx, ty, tw, h, h / 2, p.ink(on ? t.accent : t.line));
        p.c.round(on ? tx + tw - gap - knob : tx + gap, ty + gap, knob, knob, knob / 2, p.ink(on ? 0xFFFFFFFF : t.muted));
        end = tx - p.px(kPad);
    } else if (item.type == ui::Type::Link) {
        p.c.textMid("\xE2\x80\xBA", right, middle - p.px(0.002f), p.px(0.028f), quiet, Align::Right);
        end = right - p.px(0.022f);
        if (!row.value.empty()) {
            const std::string value = fit(p.c, row.value, p.px(kSmall), w * 0.35f);
            p.c.textMid(value, end, middle, p.px(kSmall), quiet, Align::Right);
            end -= p.c.textWidth(value, p.px(kSmall)) + p.px(kPad);
        }
    } else if (item.type == ui::Type::List) {
        const float size = p.px(0.019f), arrow = p.px(0.017f), inner = p.px(0.010f), h = p.px(0.031f);
        const std::string value = fit(p.c, row.value, size, w * 0.46f - (arrow + inner) * 2);
        const float width = std::ceil(p.c.textWidth(value, size) + inner * 2 + (selected ? arrow * 2 : 0));
        const float fx = std::round(right - width) + p.px(0.005f);
        p.c.card(fx, std::round(middle - h / 2), width, h, p.px(0.0075f), p.line(), p.ink(selected ? t.selectedBorder : t.border), p.ink(t.surface), p.ink(t.surface));
        p.c.textMid(value, fx + width / 2, middle, size, p.ink(t.text), Align::Center);
        if (selected) {
            p.c.textMid("\xE2\x80\xB9", fx + inner, middle - p.px(0.0015f), p.px(0.024f), p.ink(t.text));
            p.c.textMid("\xE2\x80\xBA", fx + width - inner, middle - p.px(0.0015f), p.px(0.024f), p.ink(t.text), Align::Right);
        }
        end = fx - p.px(kPad);
    } else if (item.type == ui::Type::Int || item.type == ui::Type::Float) {
        const std::string value = fit(p.c, row.value, p.px(kLabel), w * 0.25f);
        const float valueWidth = std::max(p.c.textWidth(value, p.px(kLabel)), p.px(0.050f));
        p.c.textMid(value, right, middle, p.px(kLabel), quiet, Align::Right);
        const float track = p.px(0.085f), h = std::max(3.f, p.px(0.0052f)), knob = p.px(0.0145f);
        const float tx = std::round(right - valueWidth - p.px(0.010f) - track), ty = std::round(middle - h / 2);
        const float filled = std::round((track - knob) * std::clamp(row.part, 0.f, 1.f));
        p.c.round(tx, ty, track, h, h / 2, p.ink(t.line));
        p.c.round(tx, ty, filled + knob / 2, h, h / 2, p.ink(t.accent));
        p.c.round(tx + filled, std::round(middle - knob / 2), knob, knob, knob / 2, p.ink(selected ? 0xFFFFFFFF : t.accent));
        end = tx - p.px(kPad);
    } else if (!row.value.empty()) {
        const std::string value = fit(p.c, row.value, p.px(0.019f), w * 0.5f);
        p.c.textMid(value, right, middle, p.px(0.019f), quiet, Align::Right);
        end = right - p.c.textWidth(value, p.px(0.019f)) - p.px(kPad);
    }
    if (item.badge == ui::Badge::Exp) end = tag(p, i18n::tr("EXP"), end, middle, selected ? t.onSelected : t.warning) - p.px(kPad);
    const std::string text = fit(p.c, item.label, p.px(kLabel), end - left - (row.isNew ? p.px(0.016f) : 0));
    p.c.textMid(text, left, middle, p.px(kLabel), label);
    if (row.isNew) {
        const float dot = p.px(0.0085f);
        p.c.round(std::round(left + p.c.textWidth(text, p.px(kLabel)) + p.px(0.007f)), std::round(middle - dot / 2), dot, dot, dot / 2, p.ink(t.accent2));
    }
}

}  // namespace

int pictureFor(const std::string& image) {
    static const std::map<std::string, Picture> known = {
        {"player", Picture::Player}, {"weapons", Picture::Weapon}, {"vehicle_options", Picture::Vehicle}, {"vicestation_music", Picture::Music},
        {"teleport", Picture::Teleport}, {"vice_codex", Picture::Teleport}, {"world", Picture::World}, {"menu_settings", Picture::Settings},
        {"bogdy", Picture::About}, {"spawner", Picture::Vehicle}, {"npc_inspector", Picture::Profile},
    };
    const auto found = known.find(image);
    return found == known.end() ? -1 : static_cast<int>(found->second);
}

void draw(const Frame& f) {
    HookCanvas& c = canvas();
    c.beginFrame();
    const Theme& t = themes()[0];
    const Pen p{c, t, std::round(c.width() * ui::settings.width / kPanel), f.shown};
    const float w = p.px(kPanel), x = std::round(c.width() * ui::settings.x - (1 - f.shown) * p.px(0.03f));
    const float left = x + p.px(kInset) + p.px(kPad), right = x + w - p.px(kInset) - p.px(kPad);
    float y = std::round(c.height() * ui::settings.y);

    // A ajuda aparece inteira: a caixa cresce com ela e, se faltar tela, a letra diminui um pouco.
    const float listHeight = p.px(kRow) * std::max<size_t>(f.rows.size(), 1), hintHeight = f.hints.empty() ? p.px(kInset) : p.px(kHints);
    const float chrome = p.px(kHeader) + p.px(kBar) + listHeight + p.px(kInset) * 3 + hintHeight;
    static std::string helpFor;
    static float helpUnit = 0, helpRoom = 0, helpSize = 0;
    static std::vector<std::string> help;
    const float room = c.height() * 0.985f - y - chrome;
    if (f.help != helpFor || p.unit != helpUnit || std::fabs(room - helpRoom) > 1) {
        for (const float scale : {1.f, 0.9f, 0.8f}) {
            helpSize = p.px(kSmall * scale);
            help = wrap(c, f.help, helpSize, right - left, 40);
            if (help.size() * std::round(helpSize * 1.38f) <= room) break;
        }
        helpFor = f.help;
        helpUnit = p.unit;
        helpRoom = room;
    }
    const float helpLine = std::round(helpSize * 1.38f), helpHeight = std::max(p.px(kHelpLine) * 2, helpLine * help.size());

    c.card(x, y, w, chrome + helpHeight, p.px(kRadius), p.line(), p.ink(t.border), p.ink(t.panelTop), p.ink(t.panelEnd));
    if (!ui::settings.showLogo || !c.picture(Picture::Header, x, y, w, p.px(kHeader), p.shown))
        c.textMid("VIceMenu", left, y + p.px(kHeader) / 2, p.px(0.046f), p.ink(t.text));
    y += p.px(kHeader);

    float middle = y + std::round(p.px(kBar) / 2), titleRight = right;
    if (f.count > 0) {
        const std::string where = std::to_string(f.selected + 1) + " / " + std::to_string(f.count);
        const float tw = std::ceil(c.textWidth(where, p.px(0.0155f)) + p.px(0.018f)), th = p.px(0.0245f);
        titleRight = std::round(right - tw);
        c.round(titleRight, std::round(middle - th / 2), tw, th, th / 2, p.ink(t.surface));
        c.textMid(where, titleRight + tw / 2, middle, p.px(0.0155f), p.ink(t.muted), Align::Center);
    }
    if (!f.filter.empty()) {
        const std::string text = "\"" + fit(c, f.filter, p.px(kSmall), w * 0.25f) + "\"";
        c.textMid(text, titleRight - p.px(kPad), middle, p.px(kSmall), p.ink(t.cool), Align::Right);
        titleRight -= c.textWidth(text, p.px(kSmall)) + p.px(kPad);
    }
    c.textMid(fit(c, f.title, p.px(0.0245f), titleRight - left - p.px(kPad)), left, middle, p.px(0.0245f), p.ink(t.accent2));
    y += p.px(kBar);

    const float listTop = y;
    if (f.rows.empty()) {
        c.textMid(f.empty, x + w / 2, y + p.px(kRow) / 2, p.px(kLabel), p.ink(t.muted), Align::Center);
    } else {
        const float gap = std::max(1.f, p.px(0.0014f));
        c.card(x + p.px(kInset), y + std::round(f.highlight * p.px(kRow)) + gap, w - p.px(kInset) * 2, p.px(kRow) - gap * 2, p.px(0.0095f), p.line(),
               p.ink(t.selectedBorder), p.ink(t.selectedTop), p.ink(t.selectedEnd));
        for (size_t i = 0; i < f.rows.size(); i++)
            drawRow(p, f.rows[i], f.icons, x + p.px(kInset), y + p.px(kRow) * i, w - p.px(kInset) * 2, static_cast<int>(i) == f.selected - f.top);
        const int visible = static_cast<int>(f.rows.size());
        if (f.count > visible) {
            const float bar = std::max(2.f, p.px(0.0032f)), length = std::max(p.px(0.02f), std::round(listHeight * visible / f.count));
            c.round(x + w - std::round((p.px(kInset) + bar) / 2), y + std::round((listHeight - length) * f.top / (f.count - visible)), bar, length, bar / 2, p.ink(t.cool));
        }
    }
    y += listHeight + p.px(kInset);

    c.rect(left, y, right - left, std::max(1.f, p.px(0.001f)), p.ink(t.line));
    y += p.px(kInset);
    for (size_t i = 0; i < help.size(); i++) c.textMid(help[i], left, y + helpLine * (i + 0.5f), helpSize, p.ink(t.muted));
    y += helpHeight;

    middle = y + std::round(p.px(kHints) / 2);
    float at = left;
    for (const Hint& hint : f.hints) {
        const float size = p.px(0.016f), h = p.px(0.0255f), cap = std::max(h, std::ceil(c.textWidth(hint.key, size) + p.px(0.014f)));
        if (at + cap + p.px(0.008f) + c.textWidth(hint.what, size) > right + p.px(kPad)) continue;  // não cabe inteira
        c.card(at, std::round(middle - h / 2), cap, h, p.px(0.0065f), std::max(1.f, p.px(0.001f)), p.ink(t.border), p.ink(t.surface), p.ink(t.surface));
        c.textMid(hint.key, at + cap / 2, middle, size, p.ink(t.text), Align::Center);
        at = std::round(at + cap + p.px(0.008f));
        c.textMid(hint.what, at, middle, size, p.ink(t.muted));
        at = std::round(at + c.textWidth(hint.what, size) + p.px(0.018f));
    }

    if (f.typing) {
        const float bw = w - p.px(kInset) * 2, bx = x + p.px(kInset), by = listTop + p.px(kInset), bh = p.px(0.115f);
        c.card(bx, by, bw, bh, p.px(kRadius), p.line(), p.ink(t.accent), p.ink(0x2B1236FF), p.ink(0x15122BFF));
        c.textMid(fit(c, f.prompt, p.px(kSmall), bw - p.px(kPad) * 2), bx + p.px(kPad), by + p.px(0.020f), p.px(kSmall), p.ink(t.accent2));
        c.card(bx + p.px(kPad), by + p.px(0.036f), bw - p.px(kPad) * 2, p.px(0.038f), p.px(0.0075f), p.line(), p.ink(t.border), p.ink(t.surface), p.ink(t.surface));
        c.textMid(fit(c, f.typed, p.px(kLabel), bw - p.px(kPad) * 4) , bx + p.px(kPad) * 2, by + p.px(0.055f), p.px(kLabel), p.ink(t.text));
        c.textMid(fit(c, f.typingHelp, p.px(0.0155f), bw - p.px(kPad) * 2), bx + p.px(kPad), by + p.px(0.095f), p.px(0.0155f), p.ink(t.muted));
    }
}

void drawNotes(const std::vector<Note>& notes) {
    HookCanvas& c = canvas();
    c.beginFrame();
    const Theme& t = themes()[0];
    const float unit = std::round(c.height());
    float y = std::round(c.height() * kY);
    for (const Note& note : notes) {
        const Pen p{c, t, unit, note.shown};
        const float w = p.px(0.40f), x = c.width() - std::round(c.width() * kX) - w, dot = p.px(0.0095f), text = p.px(kPad) * 1.3f + dot + p.px(0.011f);
        const std::vector<std::string> lines = wrap(c, note.text, p.px(kSmall), w - text - p.px(kPad), 6);
        const float h = std::round(p.px(kHelpLine) * lines.size() + p.px(kPad) * 1.7f);
        c.card(x, y, w, h, p.px(0.012f), p.line(), p.ink(t.border), p.ink(t.panelTop), p.ink(t.panelEnd));
        float line = y + h / 2 - p.px(kHelpLine) * (lines.size() - 1) / 2.f;
        c.round(x + std::round(p.px(kPad) * 1.3f), std::round(line - dot / 2), dot, dot, dot / 2, p.ink(t.accent));
        for (const std::string& one : lines) {
            c.textMid(one, x + text, line, p.px(kSmall), p.ink(t.text));
            line += p.px(kHelpLine);
        }
        y += h + p.px(0.008f);
    }
}

}  // namespace vicelook
