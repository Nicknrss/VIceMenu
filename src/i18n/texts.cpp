#include "i18n/texts.h"

#include <map>
#include <unordered_map>

#include "config/ini.h"
#include "core/files.h"

namespace vicemenu {

namespace {

std::unordered_map<std::string, std::string> g_texts;
std::map<std::string, std::string> g_shown;  // o que tr() já devolveu

void replaceAll(std::string& text, std::string_view from, std::string_view to) {
    for (size_t at = 0; (at = text.find(from, at)) != std::string::npos; at += to.size()) text.replace(at, from.size(), to);
}

}  // namespace

const std::vector<Language>& languages() {
    static const std::vector<Language> list = {
        {"en-US", "English"},   {"pt-BR", "Português"}, {"es-MX", "Español"}, {"fr-FR", "Français"},
        {"de-DE", "Deutsch"},   {"ru-RU", "Русский"},   {"tr-TR", "Türkçe"},  {"zh-CN", "简体中文"},
    };
    return list;
}

int languageIndex(std::string_view code) {
    const std::string wanted = lower(trim(code));
    for (size_t i = 0; i < languages().size(); i++)
        if (lower(languages()[i].code) == wanted) return static_cast<int>(i);
    return 0;
}

bool loadLanguage(const std::filesystem::path& langDir, std::string_view code) {
    g_texts.clear();
    const int index = languageIndex(code);
    if (index == 0) return true;
    std::string text;
    if (readFile(langDir / (std::string(languages()[index].code) + ".ini"), text) != ReadResult::Ok) return false;
    useLanguageText(text);
    return true;
}

void useLanguageText(std::string_view rest) {
    g_texts.clear();
    if (rest.substr(0, 3) == "\xEF\xBB\xBF") rest.remove_prefix(3);
    while (!rest.empty()) {
        const size_t end = rest.find('\n');
        const std::string_view line = trim(rest.substr(0, end));
        const size_t eq = line.find('=');
        if (!line.empty() && line[0] != '#' && line[0] != ';' && eq != std::string_view::npos && !trim(line.substr(eq + 1)).empty())
            g_texts.emplace(trim(line.substr(0, eq)), trim(line.substr(eq + 1)));
        if (end == std::string_view::npos) break;
        rest.remove_prefix(end + 1);
    }
}

std::string tr(const char* key, const char* english) {
    const auto it = g_texts.find(key);
    return g_shown[key] = it == g_texts.end() ? std::string(english) : it->second;
}

std::string keyOfText(const std::string& text) {
    for (const auto& [key, shown] : g_shown)
        if (shown == text) return key;
    return text;
}

std::string textOfKey(const std::string& key) {
    const auto it = g_shown.find(key);
    return it == g_shown.end() ? key : it->second;
}

std::string fillIn(std::string text, std::string_view a, std::string_view b) {
    replaceAll(text, "{0}", a);
    replaceAll(text, "{1}", b);
    return text;
}

}  // namespace vicemenu
