// Carrega o VIceMenu.asi compilado num ViceHook simulado e usa o menu como o jogador usaria. Não é teste no jogo.
//   e2e <VIceMenu.asi> <ViceHook simulado> <ViceHook de verdade> <pasta de dados> <tecla esperada> [imagem.png]
// A tecla depende do nome do executável: a cópia chamada victory-amd.exe confere o F2.
#include <windows.h>

#include <functional>
#include <regex>

#include "check.h"
#include "config/ini.h"
#include "core/files.h"
#include "fake_hook.h"
#include "game/models.h"
#include "input/shortcut.h"

using namespace vicemenu;
namespace fs = std::filesystem;

// O .asi só pode pedir funções que o ViceHook.dll do pacote tem, e nenhuma das que faltam nos antigos.
static void importsExist(HMODULE asi, const fs::path& realHook) {
    HMODULE real = LoadLibraryExW(realHook.c_str(), nullptr, DONT_RESOLVE_DLL_REFERENCES);  // sem rodar o DllMain dele
    CHECK(real != nullptr);
    if (!real) return;
    auto base = reinterpret_cast<BYTE*>(asi);
    auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    auto entry = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    int found = 0;
    for (; entry->Name; entry++) {
        if (_stricmp(reinterpret_cast<char*>(base + entry->Name), "ViceHook.dll")) continue;
        for (auto thunk = reinterpret_cast<IMAGE_THUNK_DATA*>(base + entry->OriginalFirstThunk); thunk->u1.AddressOfData; thunk++) {
            const std::string name = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base + thunk->u1.AddressOfData)->Name;
            found++;
            CHECK(GetProcAddress(real, name.c_str()) != nullptr);
            CHECK(name != "getPadState" && name != "gameInView");
        }
    }
    CHECK(found >= 8);
    FreeLibrary(real);
}

int wmain(int argc, wchar_t** argv) {
    SetConsoleOutputCP(CP_UTF8);
    if (argc < 6) return 2;
    const fs::path mods = fs::temp_directory_path() / (L"vicemenu e2e ção " + std::to_wstring(GetCurrentProcessId()));
    const fs::path data = mods / L"VIceMenu", ini = data / L"settings.ini";
    fs::create_directories(mods / L"copia");
    fs::copy(argv[4], data, fs::copy_options::recursive);
    fs::copy_file(argv[2], mods / L"ViceHook.dll");
    fs::copy_file(argv[1], mods / L"copia" / L"VIceMenu.asi");  // como no ViceHook, o .asi roda de outra pasta
    // Um arquivo como o que o launcher e o menu antigo deixam
    writeFileAtomic(ini, "language=pt-BR\nvicestation_language=pt-BR\nmenu_pad=LB+Up\nvicestation_pad=LB+Up\ntheme=3\nantigo=1\n");

    HWND window = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"STATIC", L"", WS_POPUP, -8000, -8000, 1920, 1080, nullptr, nullptr, nullptr, nullptr);
    ShowWindow(window, SW_SHOWNOACTIVATE);

    HMODULE hook = LoadLibraryW((mods / L"ViceHook.dll").c_str());
    HMODULE asi = LoadLibraryW((mods / L"copia" / L"VIceMenu.asi").c_str());
    CHECK(hook && asi);
    if (!hook || !asi) return finish("e2e");
    auto key = reinterpret_cast<SimKey>(GetProcAddress(hook, "simKey"));
    auto step = reinterpret_cast<SimFrame>(GetProcAddress(hook, "simFrame"));
    auto blocked = reinterpret_cast<SimBlocked>(GetProcAddress(hook, "simBlocked"));
    auto hasText = reinterpret_cast<SimHasText>(GetProcAddress(hook, "simHasText"));
    auto snapshot = reinterpret_cast<SimSnapshot>(GetProcAddress(hook, "simSnapshot"));
    auto run = [&](int ms) { for (const ULONGLONG until = GetTickCount64() + ms; GetTickCount64() < until; Sleep(8)) step(); };
    auto tap = [&](int vk) { key(vk, TRUE); run(30); key(vk, FALSE); run(30); };
    auto read = [&](const fs::path& path) { std::string text; readFile(path, text); return text; };
    auto shot = [&](const wchar_t* name) {  // só na execução que recebeu a imagem
        if (argc > 6) CHECK(snapshot((fs::path(argv[6]).parent_path() / name).c_str(), 1920, 1080));
    };
    const int openKey = parseMenuKey(fs::path(argv[5]).string());

    importsExist(asi, argv[3]);

    run(100);
    CHECK(std::regex_search(read(mods / L"ViceHook.log"), std::regex("\\[VIceMenu\\] v[\\d.]+ ready")));  // o do VIceStation
    CHECK(hasText("VIceMenu pronto"));
    CHECK(!hasText("Menu principal"));
    CHECK_EQ(blocked(), 0u);

    tap(openKey == VK_F4 ? VK_F2 : VK_F4);
    CHECK(!hasText("Menu principal"));
    tap(openKey);
    run(400);
    CHECK(hasText("Menu principal"));
    CHECK_EQ(blocked(), 3u);
    if (argc > 6) CHECK(snapshot(argv[6], 1920, 1080));
    tap(openKey);
    run(500);
    CHECK(!hasText("Menu principal"));
    CHECK_EQ(blocked(), 0u);

    // Pelo controle, com o atalho que o VIceStation gravou
    key(VK_GAMEPAD_LEFT_SHOULDER, TRUE);
    key(VK_GAMEPAD_DPAD_UP, TRUE);
    run(300);
    CHECK(hasText("Menu principal"));
    key(VK_GAMEPAD_DPAD_UP, FALSE);
    key(VK_GAMEPAD_LEFT_SHOULDER, FALSE);
    tap(VK_GAMEPAD_DPAD_DOWN);  // Personagens, Veículos, Configurações
    tap(VK_GAMEPAD_DPAD_DOWN);
    tap(VK_GAMEPAD_A);
    run(200);
    CHECK(hasText("Tamanho"));
    tap(VK_GAMEPAD_DPAD_RIGHT);
    CHECK(hasText("105%"));
    run(900);
    CHECK_EQ(IniFile::parse(read(ini)).get("vm.size").value_or(""), "105");

    // Idioma: o último item, a um toque para cima
    tap(VK_GAMEPAD_DPAD_UP);
    tap(VK_GAMEPAD_DPAD_RIGHT);
    run(100);
    CHECK(hasText("Idioma"));  // es-MX usa a mesma palavra
    CHECK(hasText("Cambia al instante."));
    tap(VK_GAMEPAD_B);

    // Fechar com B: o jogo só volta a receber os comandos quando o botão é solto
    key(VK_GAMEPAD_B, TRUE);
    run(100);
    CHECK_EQ(blocked(), 3u);
    key(VK_GAMEPAD_B, FALSE);
    run(300);
    CHECK_EQ(blocked(), 0u);
    const IniFile saved = IniFile::parse(read(ini));
    CHECK_EQ(saved.get("language").value_or(""), "es-MX");
    CHECK_EQ(saved.get("vicestation_language").value_or(""), "pt-BR");
    CHECK_EQ(saved.get("vicestation_pad").value_or(""), "LB+Up");
    CHECK_EQ(saved.get("antigo").value_or(""), "1");
    CHECK_EQ(saved.get("theme").value_or(""), "3");

    // Personagens: o primeiro item da lista volta; o terceiro é o Niko
    auto playerModel = reinterpret_cast<SimPlayerModel>(GetProcAddress(hook, "simPlayerModel"));
    auto people = reinterpret_cast<SimVehicles>(GetProcAddress(hook, "simPeople"));
    auto vehicles = reinterpret_cast<SimVehicles>(GetProcAddress(hook, "simVehicles"));
    auto set = reinterpret_cast<SimSet>(GetProcAddress(hook, "simSet"));
    const uint64_t own = playerModel(), niko = modelKey("cs_hitman");
    const int before = people();
    tap(openKey);
    tap(VK_UP);
    tap(VK_UP);
    tap(VK_RETURN);
    CHECK(hasText("Personajes"));
    tap(VK_DOWN);
    tap(VK_DOWN);
    CHECK(hasText("Niko Bellic (The Hitman)"));
    key(VK_RETURN, TRUE);  // a criação leva quadros, e o menu continua na tela em todos
    for (int i = 0; i < 12; i++) {
        step();
        CHECK(hasText("Niko Bellic (The Hitman)"));
    }
    key(VK_RETURN, FALSE);
    run(60);
    CHECK_EQ(playerModel(), niko);
    CHECK_EQ(people(), before + 1);
    CHECK(hasText("Ahora eres Niko Bellic"));
    run(200);
    shot(L"e2e-personagens.png");
    tap(VK_DOWN);
    tap(VK_RETURN);
    run(100);
    CHECK_EQ(playerModel(), modelKey("cs_brian_heder"));
    CHECK_EQ(people(), before + 1);  // o Niko saiu do mundo; o original continua guardado
    set(kSimRefuse, 1);
    tap(VK_RETURN);
    run(100);
    CHECK_EQ(playerModel(), modelKey("cs_brian_heder"));
    CHECK(hasText("no creó este modelo"));
    set(kSimRefuse, 0);

    // Veículos: Supercarros, o primeiro modelo, duas vezes
    tap(VK_BACK);
    tap(VK_DOWN);
    tap(VK_RETURN);
    tap(VK_RETURN);
    tap(VK_RETURN);
    run(100);
    CHECK_EQ(vehicles(), 1);
    tap(VK_DOWN);
    tap(VK_RETURN);
    run(100);
    CHECK_EQ(vehicles(), 1);  // um de cada vez
    shot(L"e2e-superesportivos.png");
    tap(VK_BACK);
    run(200);
    shot(L"e2e-veiculos.png");
    tap(VK_BACK);
    tap(VK_UP);
    tap(VK_RETURN);
    tap(VK_RETURN);
    run(100);
    CHECK(hasText("Primero sal del vehículo"));  // dirigindo não troca
    CHECK_EQ(playerModel(), modelKey("cs_brian_heder"));
    set(kSimSeat, 0);
    tap(openKey);
    run(300);

    // Recarregar os plugins (Insert, no ViceHook), com o personagem trocado
    FreeLibrary(asi);
    run(50);
    asi = LoadLibraryW((mods / L"copia" / L"VIceMenu.asi").c_str());
    run(100);
    tap(openKey);
    run(300);
    CHECK(hasText("Menú principal"));
    tap(VK_RETURN);
    tap(VK_RETURN);
    run(100);
    CHECK_EQ(playerModel(), own);
    CHECK_EQ(people(), before);
    // Uma missão troca o jogador sozinha: o modelo some e o menu esquece a troca
    tap(VK_DOWN);
    tap(VK_DOWN);
    tap(VK_RETURN);
    run(100);
    CHECK_EQ(playerModel(), niko);
    set(kSimStorySwap, 2);
    run(700);
    CHECK_EQ(people(), before);
    tap(VK_UP);
    tap(VK_UP);
    tap(VK_RETURN);
    run(100);
    CHECK(hasText("Ya eres tu personaje"));

    FreeLibrary(asi);
    FreeLibrary(hook);
    DestroyWindow(window);
    std::error_code ignored;
    fs::remove_all(mods, ignored);
    return finish("e2e");
}
