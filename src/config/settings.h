// As opções do menu, em VIceMenu\settings.ini. As chaves do contrato são menu_pad e language; as só nossas começam
// com "vm.", porque o menu antigo usa o mesmo arquivo e uma chave dele não pode ser lida com outro sentido.
#pragma once
#include <filesystem>
#include <map>
#include <string>

#include "config/cheats.h"
#include "config/ini.h"
#include "input/shortcut.h"

namespace vicemenu {

struct Settings {
    Shortcut shortcut;
    int menuKey = 0;  // 0: a tecla padrão do port
    std::string language = "en-US";
    int size = 100;  // porcentagem
    bool rightSide = false;
    std::string theme = "sunset";
    bool animations = true;
    bool spawnInside = true, spawnReplace = true, spawnClean = true;
    int teleportAbove = 0;  // metros acima da superfície
    bool shareLive = false;  // a posição, num arquivo deste PC, para o VIce Codex
    Cheats cheats;

    static constexpr int kMinSize = 80, kMaxSize = 130, kMaxAbove = 100;
    // Um valor ausente ou inválido fica no padrão.
    static Settings read(const IniFile& ini);
};

// Grava as mudanças um pouco depois da última, relendo o arquivo para não desfazer o que outro programa escreveu.
class SettingsFile {
public:
    explicit SettingsFile(std::filesystem::path path) : path_(std::move(path)) {}

    Settings load() const;
    void set(const std::string& key, const std::string& value, double now);
    bool due(double now) const { return !pending_.empty() && now >= saveAt_; }
    bool pending() const { return !pending_.empty(); }
    bool save();  // false quando não deu para gravar; as mudanças continuam pendentes até discard()
    void discard() { pending_.clear(); }

private:
    std::filesystem::path path_;
    std::map<std::string, std::string> pending_;
    double saveAt_ = 0;
};

}  // namespace vicemenu
