// Junta as partes: opções, idioma, entrada, menu e desenho.
#pragma once
#include <filesystem>
#include <string>

#include "config/settings.h"
#include "core/hook.h"
#include "game/character.h"
#include "game/jobs.h"
#include "game/vehicles.h"
#include "input/input.h"
#include "ui/view.h"

namespace vicemenu {

class App {
public:
    App();
    void onKey(int vk, bool up, bool alt);
    void frame();
    void work();  // um quadro da fibra de trabalho

    // Para as páginas
    Menu menu;
    Notices notices;
    Settings settings;
    Jobs jobs;
    Character character;  // só dentro de um trabalho de `jobs`, como `vehicles`
    Vehicles vehicles;
    void save(const char* key, const std::string& value);  // chave do settings.ini
    void setLanguage(int index);
    void setTheme(int index);
    void refreshLook();

private:
    void toggleMenu();

    std::filesystem::path dir_;
    SettingsFile file_;
    HookCanvas canvas_;
    Input input_;
    MenuView view_;
    Look look_;
    double now_ = 0;
    double watchAt_ = 0;
    double releaseUntil_ = 0;  // depois de fechar, segura os comandos do jogo até as teclas do menu serem soltas
};

double seconds();

}  // namespace vicemenu
