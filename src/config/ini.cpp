#include "config/ini.h"

namespace vicemenu {

std::string_view trim(std::string_view text) {
    const char* blank = " \t\r\n";
    const size_t from = text.find_first_not_of(blank);
    if (from == std::string_view::npos) return {};
    return text.substr(from, text.find_last_not_of(blank) - from + 1);
}

std::string lower(std::string_view text) {
    std::string out(text);
    for (char& c : out)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return out;
}

namespace {

// Chave da linha, ou vazio quando ela não é "chave=valor".
std::string_view keyOf(std::string_view line) {
    line = trim(line);
    if (line.empty() || line[0] == '#' || line[0] == ';') return {};
    const size_t eq = line.find('=');
    return eq == std::string_view::npos ? std::string_view{} : trim(line.substr(0, eq));
}

}  // namespace

IniFile IniFile::parse(std::string_view text) {
    IniFile ini;
    if (text.substr(0, 3) == "\xEF\xBB\xBF") text.remove_prefix(3);
    if (text.find("\r\n") != std::string_view::npos) ini.newline_ = "\r\n";
    while (!text.empty()) {
        const size_t end = text.find('\n');
        std::string_view line = text.substr(0, end);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        ini.lines_.emplace_back(line);
        if (end == std::string_view::npos) break;
        text.remove_prefix(end + 1);
    }
    return ini;
}

std::optional<std::string> IniFile::get(std::string_view key) const {
    for (const std::string& line : lines_)
        if (!key.empty() && keyOf(line) == key) return std::string(trim(std::string_view(line).substr(line.find('=') + 1)));
    return std::nullopt;
}

void IniFile::set(std::string_view key, std::string_view value) {
    std::string next = std::string(key) + "=" + std::string(value);
    for (std::string& line : lines_) {
        if (keyOf(line) == key) {
            line = std::move(next);
            return;
        }
    }
    while (!lines_.empty() && trim(lines_.back()).empty()) lines_.pop_back();
    lines_.push_back(std::move(next));
}

std::string IniFile::text() const {
    std::string out;
    for (const std::string& line : lines_) out += line + newline_;
    return out;
}

}  // namespace vicemenu
