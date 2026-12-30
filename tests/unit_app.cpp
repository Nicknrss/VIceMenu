// O VIceMenu.exe por dentro: reconhecer os ports e ligar e desligar o menu, em pastas inventadas.
#include <windows.h>

#include "app/install.h"
#include "app/window_view.h"
#include "check.h"
#include "core/files.h"
#include "record_canvas.h"

using namespace vicemenu;
namespace fs = std::filesystem;

static std::string slurp(const fs::path& path) {
    std::string text;
    readFile(path, text);
    return text;
}

static void portsAreFound(const fs::path& temp) {
    const struct { const char* folder; std::vector<const char*> files; const char* name; const char* mods; } cases[] = {
        {"larp", {"bin/larp.exe"}, "LARP City", "bin/mods"},
        {"clancy", {"bin/clancy.exe"}, "Clancy", "bin/mods"},
        {"lmb", {"bin/larp.exe", "bin/version.json", "larp-launcher.exe"}, "LARP More Better", "bin/mods"},
        {"lmb-nativo", {"larp.exe", "release-manifest.json", "larp-launcher.exe"}, "LARP More Better", "mods"},
        {"bogdy", {"victory-amd.exe", "native/victory-amd.exe"}, "VIctory Bogdy", "mods"},
        {"suspect", {"suspect-native.exe", "native/suspect-native.exe"}, "Suspect", "mods"},
        {"tequila", {"tequila.exe", "native/tequila.exe"}, "Tequila", "mods"},
        {"vodka ção", {"vodka-continued.exe"}, "Vodka Continued", "mods"},
    };
    for (const auto& c : cases) {
        const fs::path root = temp / "ports" / fs::u8path(c.folder);
        for (const char* file : c.files) writeFileAtomic(root / file, "x");
        fs::create_directories(root / "native");
        for (const fs::path& picked : {root, root / "", root / c.mods, root / "native"}) {
            const auto port = findPort(picked);
            CHECK(port.has_value());
            if (!port) continue;
            CHECK_EQ(port->name, c.name);
            CHECK(port->root == root);
            CHECK(port->modsDir == (root / c.mods).lexically_normal() || port->modsDir.lexically_normal() == (root / c.mods).lexically_normal());
        }
    }
    CHECK(!findPort(temp));
    CHECK(!findPort(temp / "ports"));
    CHECK(!findPort("Z:\\nada\\aqui"));
}

static void menuTurnsOnAndOff(const fs::path& temp, const fs::path& goodHook) {
    const fs::path root = temp / "instalar";
    writeFileAtomic(root / "tequila.exe", "x");
    const Port port = *findPort(root);
    const fs::path mods = port.modsDir;
    const Package package = {{L"VIceMenu.asi", "asi-1"}, {L"ViceHook.dll", "hook"}, {L"VIceMenu\\lang\\pt-BR.ini", "a=b"}};

    CHECK(portState(port, package) == PortState::Off);
    CHECK(turnOn(port, package) == InstallResult::Ok);
    CHECK(portState(port, package) == PortState::On);
    CHECK_EQ(slurp(mods / "VIceMenu/lang/pt-BR.ini"), "a=b");
    CHECK_EQ(portPad(port), "RB+Down");
    writeFileAtomic(mods / "VIceMenu/settings.ini", "menu_pad=LB+Up\n");
    CHECK_EQ(portPad(port), "LB+Up");
    Package newer = package;
    newer[0].bytes = "asi-2";
    CHECK(portState(port, newer) == PortState::Outdated);
    CHECK(turnOn(port, newer) == InstallResult::Ok);
    CHECK(turnOff(port, newer) == InstallResult::Ok);
    CHECK(portState(port, newer) == PortState::Off);
    CHECK(!fs::exists(mods / "ViceHook.dll"));
    CHECK_EQ(slurp(mods / "VIceMenu/settings.ini"), "menu_pad=LB+Up\n");  // as opções do jogador ficam

    // Com outro mod: o ViceHook dele serve e fica como está
    writeFileAtomic(mods / "outro.asi", "outro");
    fs::copy_file(goodHook, mods / "ViceHook.dll");
    const std::string theirs = slurp(mods / "ViceHook.dll");
    CHECK(turnOn(port, package) == InstallResult::Ok);
    CHECK(slurp(mods / "ViceHook.dll") == theirs);
    CHECK(turnOff(port, package) == InstallResult::Ok);
    CHECK(slurp(mods / "ViceHook.dll") == theirs);

    // Um que não serve é trocado, e volta ao desligar. O menu próprio do port também volta
    writeFileAtomic(mods / "ViceHook.dll", "velho");
    writeFileAtomic(mods / "BogdyMenu.asi", "do port");
    CHECK(turnOn(port, package) == InstallResult::Ok);
    CHECK_EQ(slurp(mods / "ViceHook.dll"), "hook");
    CHECK(!fs::exists(mods / "BogdyMenu.asi"));
    CHECK(turnOn(port, package) == InstallResult::Ok);  // de novo não perde o que guardou
    CHECK(turnOff(port, package) == InstallResult::Ok);
    CHECK_EQ(slurp(mods / "ViceHook.dll"), "velho");
    CHECK_EQ(slurp(mods / "BogdyMenu.asi"), "do port");
    CHECK_EQ(slurp(mods / "outro.asi"), "outro");

    // Sem poder gravar (jogo aberto, antivírus): avisa e não liga
    HANDLE lock = CreateFileW((mods / "ViceHook.dll").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    CHECK(turnOn(port, package) == InstallResult::WriteFailed);
    CHECK(portState(port, package) == PortState::Off);
    CloseHandle(lock);

    // Um port de que o VIceStation cuida não é tocado
    writeFileAtomic(mods / "VIceMenu/.vicestation", "hash\n");
    writeFileAtomic(mods / "VIceMenu.asi", "do launcher");
    CHECK(portState(port, package) == PortState::Managed);
    CHECK(turnOn(port, package) == InstallResult::Managed);
    CHECK(turnOff(port, package) == InstallResult::Managed);
    CHECK_EQ(slurp(mods / "VIceMenu.asi"), "do launcher");

    fs::remove_all(root);
    CHECK(portState(port, package) == PortState::Missing);
    CHECK(turnOn(port, package) == InstallResult::Missing);
    CHECK(!fs::exists(root));
}

static void windowAnswersClicks() {
    WindowState state;
    for (int i = 0; i < 6; i++) state.ports.push_back({{"Um port de nome bem comprido para a linha", "C:\\uma\\pasta\\muito\\comprida\\mesmo\\para\\caber\\inteira", "", "tequila.exe"}, PortState::On, "LB+RB+Down"});
    state.message = std::string(300, 'a');
    for (float scale : {1.f, 1.5f, 2.f}) {
        RecordCanvas canvas(kWindowWidth * scale, kWindowHeight * scale);
        drawWindow(canvas, state, {}, scale);
        for (const DrawCall& c : canvas.calls) {
            const float width = c.kind == DrawCall::Text ? canvas.textWidth(c.text, c.h * canvas.height()) : c.w * canvas.width();
            const float left = c.x * canvas.width() - (c.align == 2 ? width : c.align == 1 ? width / 2 : 0);
            CHECK(left >= -1 && left + width <= canvas.width() + 1);
        }
        CHECK(hitTest(state, 100 * scale, 505 * scale, scale).kind == Hit::Add);
        CHECK((hitTest(state, 100 * scale, 220 * scale, scale) == Hit{Hit::Switch, 0}));
        CHECK((hitTest(state, 590 * scale, 285 * scale, scale) == Hit{Hit::Forget, 1}));
        CHECK(hitTest(state, 5, 5, scale).kind == Hit::None);
    }
}

void appTests(const fs::path& temp, const fs::path& goodHook) {
    portsAreFound(temp);
    menuTurnsOnAndOff(temp, goodHook);
    windowAnswersClicks();
}
