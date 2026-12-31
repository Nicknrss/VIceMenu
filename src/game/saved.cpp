#include "game/saved.h"

#include <algorithm>
#include <charconv>
#include <cstdio>

namespace vicemenu {

namespace {

// Lê um número e o separador que vem depois dele; sem separador, só no fim da linha.
template <class T>
bool take(std::string_view& text, T& value, int base, char separator) {
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value, base);
    if (error != std::errc()) return false;
    text.remove_prefix(static_cast<size_t>(end - text.data()));
    if (text.empty()) return separator == ',';
    if (text[0] != separator) return false;
    text.remove_prefix(1);
    return true;
}

}  // namespace

std::vector<SavedSet> readSets(std::string_view text) {
    std::vector<SavedSet> out;
    while (!text.empty()) {
        const size_t end = text.find('\n');
        std::string_view line = text.substr(0, end);
        text = end == std::string_view::npos ? std::string_view{} : text.substr(end + 1);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        SavedSet set{};
        if (!take(line, set.number, 10, '=') || set.number <= 0 || !take(line, set.model, 16, ':')) continue;
        bool good = true;
        while (good && !line.empty()) {
            uint32_t id = 0;
            good = take(line, id, 16, ',');
            if (good) set.ids.push_back(id);
        }
        if (good) out.push_back(std::move(set));
    }
    return out;
}

std::string writeSets(const std::vector<SavedSet>& sets) {
    std::string out;
    char text[40];
    for (const SavedSet& set : sets) {
        snprintf(text, sizeof(text), "%d=%llx:", set.number, static_cast<unsigned long long>(set.model));
        out += text;
        for (size_t i = 0; i < set.ids.size(); i++) {
            snprintf(text, sizeof(text), "%s%x", i ? "," : "", set.ids[i]);
            out += text;
        }
        out += '\n';
    }
    return out;
}

int nextSetNumber(const std::vector<SavedSet>& sets) {
    int last = 0;
    for (const SavedSet& set : sets) last = std::max(last, set.number);
    return last + 1;
}

}  // namespace vicemenu
