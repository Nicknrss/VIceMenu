#include "config/settings.h"

#include <algorithm>
#include <charconv>

#include "core/files.h"
#include "i18n/texts.h"

namespace vicemenu {

Settings Settings::read(const IniFile& ini) {
    Settings out;
    if (const auto v = ini.get("menu_pad"))
        if (const auto pad = Shortcut::parse(*v)) out.shortcut = *pad;
    if (const auto v = ini.get("language")) out.language = languages()[languageIndex(*v)].code;
    if (const auto v = ini.get("vm.menu_key")) out.menuKey = parseMenuKey(*v);
    if (const auto v = ini.get("vm.size")) {
        int size = 0;
        const auto parsed = std::from_chars(v->data(), v->data() + v->size(), size);
        if (parsed.ec == std::errc()) out.size = std::clamp(size, kMinSize, kMaxSize);
    }
    if (const auto v = ini.get("vm.teleport_above")) {
        int metres = 0;
        const auto parsed = std::from_chars(v->data(), v->data() + v->size(), metres);
        if (parsed.ec == std::errc()) out.teleportAbove = std::clamp(metres, 0, kMaxAbove);
    }
    if (const auto v = ini.get("vm.side")) out.rightSide = lower(*v) == "right";
    if (const auto v = ini.get("vm.theme")) out.theme = lower(*v);
    if (const auto v = ini.get("vm.animations")) out.animations = *v != "0";
    if (const auto v = ini.get("vm.spawn_inside")) out.spawnInside = *v != "0";
    if (const auto v = ini.get("vm.spawn_replace")) out.spawnReplace = *v != "0";
    if (const auto v = ini.get("vm.spawn_clean")) out.spawnClean = *v != "0";
    if (const auto v = ini.get("vm.share_live")) out.shareLive = *v == "1";
    for (const CheatKey& cheat : kCheatKeys)
        if (const auto v = ini.get(cheat.key)) out.cheats.*cheat.value = *v == "1";
    return out;
}

Settings SettingsFile::load() const {
    std::string text;
    readFile(path_, text);
    return Settings::read(IniFile::parse(text));
}

void SettingsFile::set(const std::string& key, const std::string& value, double now) {
    pending_[key] = value;
    saveAt_ = now + 0.6;
}

bool SettingsFile::save() {
    if (pending_.empty()) return true;
    std::string text;
    // Existe mas não abriu: gravar agora apagaria o que está lá dentro.
    if (readFile(path_, text) == ReadResult::Failed) return false;
    IniFile ini = IniFile::parse(text);
    for (const auto& [key, value] : pending_) ini.set(key, value);
    if (!writeFileAtomic(path_, ini.text())) return false;
    pending_.clear();
    return true;
}

}  // namespace vicemenu
