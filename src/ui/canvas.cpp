#include "ui/canvas.h"

#include <algorithm>
#include <cmath>

namespace vicemenu {

namespace {

constexpr float kLineHeight = 1.33f;  // da Segoe UI
const char* const kEllipsis = "\xE2\x80\xA6";

int channel(Color c, int shift) { return static_cast<int>((c >> shift) & 0xFF); }

double luminance(Color c) {
    auto linear = [](int v) {
        const double s = v / 255.0;
        return s <= 0.03928 ? s / 12.92 : std::pow((s + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * linear(channel(c, 24)) + 0.7152 * linear(channel(c, 16)) + 0.0722 * linear(channel(c, 8));
}

// Fim do caractere UTF-8 que começa em `at`.
size_t nextChar(const std::string& text, size_t at) {
    at++;
    while (at < text.size() && (static_cast<unsigned char>(text[at]) & 0xC0) == 0x80) at++;
    return at;
}

// Quantos bytes, em caracteres inteiros, cabem com `tail` no fim.
size_t bytesThatFit(Canvas& canvas, const std::string& text, float size, float maxWidth, const char* tail) {
    std::vector<size_t> ends{0};
    for (size_t at = 0; at < text.size();) ends.push_back(at = nextChar(text, at));
    size_t low = 0, high = ends.size() - 1;
    while (low < high) {
        const size_t mid = (low + high + 1) / 2;
        if (canvas.textWidth(text.substr(0, ends[mid]) + tail, size) <= maxWidth) low = mid;
        else high = mid - 1;
    }
    return ends[low];
}

void dropTrailingSpaces(std::string& text) {
    while (!text.empty() && text.back() == ' ') text.pop_back();
}

}  // namespace

Color fade(Color color, float amount) {
    const float alpha = channel(color, 0) * std::clamp(amount, 0.f, 1.f);
    return (color & 0xFFFFFF00u) | static_cast<Color>(alpha + 0.5f);
}

Color blend(Color from, Color to, float amount) {
    const float t = std::clamp(amount, 0.f, 1.f);
    Color out = 0;
    for (int shift = 24; shift >= 0; shift -= 8) {
        const float v = channel(from, shift) + (channel(to, shift) - channel(from, shift)) * t;
        out |= static_cast<Color>(v + 0.5f) << shift;
    }
    return out;
}

double contrast(Color a, Color b) {
    const double x = luminance(a), y = luminance(b);
    return (std::max(x, y) + 0.05) / (std::min(x, y) + 0.05);
}

void Canvas::textMid(const std::string& utf8, float x, float middle, float size, Color color, Align align) {
    text(utf8, x, middle - size * kLineHeight / 2, size, color, align);
}

// Faixas em pixels inteiros: numa borda quebrada, duas vizinhas translúcidas deixariam um risco.
void Canvas::gradientDown(float x, float y, float w, float h, Color top, Color bottom) {
    const int steps = std::clamp(static_cast<int>(h / 3), 1, 24);
    float from = y;
    for (int i = 0; i < steps; i++) {
        const float to = i == steps - 1 ? y + h : std::round(y + h * (i + 1) / steps);
        rect(x, from, w, to - from, blend(top, bottom, (i + 0.5f) / steps));
        from = to;
    }
}

void Canvas::round(float x, float y, float w, float h, float radius, Color top, Color bottom) {
    if (w <= 0 || h <= 0) return;
    const float r = std::floor(std::min(radius, std::min(w, h) / 2));
    // Quanto a curva entra na linha que fica a `depth` pixels do topo.
    auto inset = [r](float depth) { return depth >= r ? 0.f : r - std::sqrt(std::max(0.f, r * r - (r - depth) * (r - depth))); };
    auto shade = [&](float at) { return blend(top, bottom, at / h); };
    for (int row = 0; row < static_cast<int>(r); row++) {
        const float wide = inset(static_cast<float>(row)), narrowed = inset(row + 1.f);
        for (const float line : {static_cast<float>(row), h - 1 - row}) {
            const Color color = shade(line + 0.5f);
            // Da primeira coluna tocada até a primeira inteira, cada pixel recebe só a parte que a curva cobre.
            const float first = std::floor(narrowed), whole = std::ceil(wide);
            for (float column = first; column < whole; column++) {
                float covered = 0;
                for (int i = 0; i < 4; i++) covered += std::clamp(column + 1 - inset(row + (i + 0.5f) / 4), 0.f, 1.f) / 4;
                const Color part = fade(color, covered);
                if (column * 2 + 1 > w) break;
                rect(x + column, y + line, 1, 1, part);
                rect(x + w - 1 - column, y + line, 1, 1, part);
            }
            rect(x + whole, y + line, w - whole * 2, 1, color);
        }
    }
    const float middle = h - r * 2;
    if (top == bottom) rect(x, y + r, w, middle, top);
    else gradientDown(x, y + r, w, middle, shade(r), shade(h - r));
}

void Canvas::card(float x, float y, float w, float h, float radius, float line, Color border, Color top, Color bottom) {
    round(x, y, w, h, radius, border);
    round(x + line, y + line, w - line * 2, h - line * 2, radius - line, top, bottom);
}

const char* pictureFile(Picture picture) {
    const char* const names[] = {"header", "player", "wanted", "money", "profile", "vehicle", "weapon", "teleport", "world", "music", "settings", "about"};
    return names[static_cast<int>(picture)];
}

std::string fit(Canvas& canvas, const std::string& text, float size, float maxWidth) {
    if (canvas.textWidth(text, size) <= maxWidth) return text;
    std::string out = text.substr(0, bytesThatFit(canvas, text, size, maxWidth, kEllipsis));
    dropTrailingSpaces(out);
    return out + kEllipsis;
}

std::vector<std::string> wrap(Canvas& canvas, const std::string& text, float size, float maxWidth, int maxLines) {
    std::vector<std::string> lines;
    std::string rest = text;
    while (!rest.empty() && static_cast<int>(lines.size()) < maxLines) {
        if (static_cast<int>(lines.size()) == maxLines - 1 || canvas.textWidth(rest, size) <= maxWidth) {
            lines.push_back(fit(canvas, rest, size, maxWidth));
            break;
        }
        size_t cut = std::max(bytesThatFit(canvas, rest, size, maxWidth, ""), nextChar(rest, 0));
        if (cut < rest.size() && rest[cut] != ' ') {
            const size_t space = rest.rfind(' ', cut);
            if (space != std::string::npos && space > 0) cut = space;
        }
        std::string line = rest.substr(0, cut);
        dropTrailingSpaces(line);
        lines.push_back(line);
        const size_t start = rest.find_first_not_of(' ', cut);
        rest = start == std::string::npos ? std::string() : rest.substr(start);
    }
    return lines;
}

}  // namespace vicemenu
