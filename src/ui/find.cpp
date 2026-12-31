#include "ui/find.h"

namespace vicemenu {

std::string plain(std::string_view utf8) {
    // De U+00E0 a U+00FF, a letra sem acento; '\0' fica como está.
    constexpr char kLatin[] = "aaaaaaaceeeeiiiidnooooo\0ouuuuyty";
    std::string out;
    for (size_t i = 0; i < utf8.size(); i++) {
        const auto c = static_cast<unsigned char>(utf8[i]);
        if (c < 0x80) {
            out += static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c);
            continue;
        }
        const auto next = i + 1 < utf8.size() ? static_cast<unsigned char>(utf8[i + 1]) : 0u;
        if (c == 0xC3 && next >= 0x80 && next <= 0xBF && kLatin[next & 0x1F]) {
            out += kLatin[next & 0x1F];
            i++;
        } else if (c == 0xD0 && next >= 0x90 && next <= 0xAF) {  // cirílico maiúsculo
            const unsigned lower = 0x410 + (next - 0x90) + 0x20;
            out += static_cast<char>(0xC0 | (lower >> 6));
            out += static_cast<char>(0x80 | (lower & 0x3F));
            i++;
        } else if (c == 0xC4 && (next == 0x9E || next == 0x9F)) {
            out += 'g';
            i++;
        } else if (c == 0xC4 && (next == 0xB0 || next == 0xB1)) {
            out += 'i';
            i++;
        } else if (c == 0xC5 && (next == 0x9E || next == 0x9F)) {
            out += 's';
            i++;
        } else {
            out += static_cast<char>(c);
        }
    }
    return out;
}

bool matches(std::string_view text, std::string_view plainQuery) {
    const std::string inside = plain(text);
    while (!plainQuery.empty()) {
        const size_t space = plainQuery.find(' ');
        const std::string_view word = plainQuery.substr(0, space);
        if (inside.find(word) == std::string::npos) return false;
        plainQuery.remove_prefix(space == std::string_view::npos ? plainQuery.size() : space + 1);
    }
    return true;
}

}  // namespace vicemenu
