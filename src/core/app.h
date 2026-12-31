// Junta as partes: opções, idioma, entrada, menu e desenho.
#pragma once
#include <filesystem>
#include <string>

#include "config/settings.h"
#include "core/hook.h"
#include "game/character.h"
#include "game/effects.h"
#include "game/jobs.h"
#include "game/overlay.h"
#include "game/people.h"
#include "game/powers.h"
#include "game/profile.h"
#include "game/saved.h"
#include "game/teleport.h"
#include "game/vehicles.h"
#include "input/input.h"
#include "remote/server.h"
#include "remote/qr.h"
#include "ui/view.h"

namespace vicemenu {

class App {
public:
    App();
    void onKey(int vk, bool up, bool alt);
    void frame();
    void work();     // um quadro da fibra de trabalho
    void sustain();  // um quadro da fibra dos efeitos
    void empower();  // um quadro da fibra dos poderes, que cria coisas e espera o jogo

    // Para as páginas
    Menu menu;
    Notices notices;
    Settings settings;
    Jobs jobs;
    Character character;  // só dentro de um trabalho de `jobs`, como `vehicles`
    Vehicles vehicles;
    Teleport teleport;  // idem
    Profile profile;
    std::vector<Place> places;
    People people;
    std::vector<SavedSet> garage, loadouts, looks, cast, scenery, moments;
    Remote remote;
    std::string plate, modelText;  // digitados nas páginas deles
    std::string missingFunctions() const;
    struct Mark { std::string page, key; };
    std::vector<Mark> favorites, recent;
    std::string query;  // o que foi digitado na busca
    int moneyPick = 2, weatherPick = 0;
    int profilePick[2] = {};  // o perfil escolhido na lista, antes do Enter
    bool savePlaces();
    void saveSets();       // garage.ini e loadouts.ini
    void saveFavorites();
    void setMenuKey(int vk);
    void setShortcut(Shortcut shortcut);
    void resetOptions();
    void setCheat(bool Cheats::*which, bool on);
    void save(const char* key, const std::string& value);  // chave do settings.ini
    void setLanguage(int index);
    void setTheme(int index);
    void refreshLook();

private:
    void toggleMenu();
    bool typeKey(int vk);  // na busca, as letras são texto
    std::string* typedText();
    void runFavorite(int index);
    void serveRemote();
    void shareLive();
    void drawQr();
    struct SetFile { const wchar_t* name; std::vector<SavedSet>* list; };
    std::vector<SetFile> setFiles();
    void followStation();  // o atalho trocado no VIceStation com o jogo aberto

    std::filesystem::path dir_;
    SettingsFile file_;
    HookCanvas canvas_;
    Input input_;
    Effects effects_;
    Powers powers_;
    Overlay overlay_;
    int favoriteKey_ = -1;
    double remoteAt_ = 0, liveAt_ = 0;
    bool liveShared_ = false;
    std::string qrText_;
    Qr qr_{};
    std::string stationStamp_;
    double stationAt_ = 0, powersAt_ = 0;
    MenuView view_;
    Look look_;
    double now_ = 0;
    double watchAt_ = 0;
    double releaseUntil_ = 0;  // depois de fechar, segura os comandos do jogo até as teclas do menu serem soltas
};

double seconds();

}  // namespace vicemenu
