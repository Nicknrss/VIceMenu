// Carrega o VIceMenu.asi compilado num ViceHook simulado e usa o menu como o jogador usaria. Não é teste no jogo.
//   e2e <VIceMenu.asi> <ViceHook simulado> <ViceHook de verdade> <pasta de dados> <tecla esperada> [imagem.png]
// A tecla depende do nome do executável: a cópia chamada victory-amd.exe confere o F2.
#include <windows.h>
#include <delayimp.h>

#include <map>
#include <regex>

#include "check.h"
#include "config/ini.h"
#include "core/files.h"
#include "fake_hook.h"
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
    auto entry = reinterpret_cast<IMAGE_DELAYLOAD_DESCRIPTOR*>(base + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_DELAY_IMPORT].VirtualAddress);
    int found = 0;
    for (; entry->DllNameRVA; entry++) {
        if (_stricmp(reinterpret_cast<char*>(base + entry->DllNameRVA), "ViceHook.dll")) continue;
        for (auto thunk = reinterpret_cast<IMAGE_THUNK_DATA*>(base + entry->ImportNameTableRVA); thunk->u1.AddressOfData; thunk++) {
            const std::string name = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base + thunk->u1.AddressOfData)->Name;
            found++;
            CHECK(GetProcAddress(real, name.c_str()) != nullptr);
            CHECK(name != "getPadState" && name != "gameInView");
        }
    }
    CHECK(found >= 8);
    FreeLibrary(real);
}

// Os textos do menu têm como chave o hash do inglês: o roteiro abaixo é em inglês e procura na tela a tradução.
static std::map<std::string, std::string> g_texts;
static std::string shown(const std::string& english) {
    uint64_t hash = 14695981039346656037ull;
    for (const unsigned char c : english) hash = (hash ^ c) * 1099511628211ull;
    char key[32];
    snprintf(key, sizeof(key), "text.%016llX", static_cast<unsigned long long>(hash));
    const auto found = g_texts.find(key);
    return found == g_texts.end() ? english : found->second;
}

int wmain(int argc, wchar_t** argv) {
    SetConsoleOutputCP(CP_UTF8);
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 6) return 2;
    const fs::path mods = fs::temp_directory_path() / (L"vicemenu e2e ção " + std::to_wstring(GetCurrentProcessId()));
    const fs::path data = mods / L"VIceMenu", ini = data / L"settings.ini";
    fs::create_directories(mods / L"copia");
    fs::copy(argv[4], data, fs::copy_options::recursive);
    fs::copy_file(argv[2], mods / L"ViceHook.dll");
    fs::copy_file(argv[1], mods / L"copia" / L"VIceMenu.asi");  // o .asi pode rodar de outra pasta
    auto read = [&](const fs::path& path) { std::string text; readFile(path, text); return text; };
    {
        const std::string text = read(data / L"locales" / L"pt-BR.ini");
        static const std::regex line("(text\\.[0-9A-F]{16})=([^\r\n]*)");
        for (std::sregex_iterator it(text.begin(), text.end(), line), end; it != end; ++it) g_texts[(*it)[1]] = (*it)[2];
    }
    CHECK(g_texts.size() > 1000);
    // Um arquivo como o que o launcher e a 0.5 deixam
    writeFileAtomic(ini, "language=pt-BR\nvicestation_language=pt-BR\nmenu_pad=LB+Up\nvicestation_pad=LB+Up\nantigo=1\nvm.teleport_above=0\n");
    writeFileAtomic(data / L"places.ini", "1=10.000 20.000 30.000 1.500\n");

    HWND window = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"STATIC", L"", WS_POPUP, -8000, -8000, 1920, 1080, nullptr, nullptr, nullptr, nullptr);
    ShowWindow(window, SW_SHOWNOACTIVATE);

    HMODULE hook = LoadLibraryW((mods / L"ViceHook.dll").c_str());
    HMODULE asi = LoadLibraryW((mods / L"copia" / L"VIceMenu.asi").c_str());
    CHECK(hook && asi);
    if (!hook || !asi) return finish("e2e");
    auto key = reinterpret_cast<SimKey>(GetProcAddress(hook, "simKey"));
    auto step = reinterpret_cast<SimFrame>(GetProcAddress(hook, "simFrame"));
    auto blocked = reinterpret_cast<SimBlocked>(GetProcAddress(hook, "simBlocked"));
    auto textOnScreen = reinterpret_cast<SimHasText>(GetProcAddress(hook, "simHasText"));
    auto selectedText = reinterpret_cast<SimHasText>(GetProcAddress(hook, "simSelected"));
    auto snapshot = reinterpret_cast<SimSnapshot>(GetProcAddress(hook, "simSnapshot"));
    auto set = reinterpret_cast<SimSet>(GetProcAddress(hook, "simSet"));
    auto get = reinterpret_cast<SimGet>(GetProcAddress(hook, "simGet"));
    auto vehicles = reinterpret_cast<SimVehicles>(GetProcAddress(hook, "simVehicles"));
    auto run = [&](int ms) { for (const ULONGLONG until = GetTickCount64() + ms; GetTickCount64() < until; Sleep(8)) step(); };
    auto tap = [&](int vk) { key(vk, TRUE); run(30); key(vk, FALSE); run(30); };
    auto hasText = [&](const std::string& english) { return textOnScreen(shown(english).c_str()) != FALSE; };
    auto waitText = [&](const std::string& english, int ms) {
        for (const ULONGLONG until = GetTickCount64() + ms; GetTickCount64() < until && !hasText(english);) run(20);
        return hasText(english);
    };
    auto shot = [&](const wchar_t* name) {  // só na execução que recebeu a imagem
        run(250);
        if (argc > 6) CHECK(snapshot((fs::path(argv[6]).parent_path() / name).c_str(), 1920, 1080));
    };
    // A base lê os controles numa linha própria, que segura o .asi por mais um instante depois de descarregado
    auto unload = [&] {
        FreeLibrary(asi);
        for (int i = 0; i < 100 && GetModuleHandleW(L"VIceMenu.asi"); i++) Sleep(100);
        CHECK(!GetModuleHandleW(L"VIceMenu.asi"));
    };
    const int openKey = parseMenuKey(fs::path(argv[5]).string());
    // O fim de um nome comprido pode sair cortado na tela
    auto isAt = [&](const std::string& english) { return selectedText(shown(english).substr(0, 24).c_str()) != FALSE; };
    auto to = [&](const std::string& english) {
        for (int i = 0; i < 120 && !isAt(english); i++) { key(VK_DOWN, TRUE); step(); step(); key(VK_DOWN, FALSE); step(); run(10); }
        if (!isAt(english)) printf("não achou o item: %s\n", english.c_str());
        CHECK(isAt(english));
        if (!isAt(english)) {  // sem ele o resto do roteiro não faz sentido
            snapshot(fs::path(argv[1]).parent_path().append(openKey == VK_F2 ? L"falha-f2.png" : L"falha-f4.png").c_str(), 1920, 1080);
            TerminateProcess(GetCurrentProcess(), finish("e2e"));
        }
    };
    auto use = [&](const std::string& english) { to(english); tap(VK_RETURN); run(150); };

    importsExist(asi, argv[3]);

    run(300);
    const std::string log = read(mods / L"ViceHook.log");
    CHECK(std::regex_search(log, std::regex("\\[VIceMenu\\] v[\\d.]+ ready")));  // o que o VIceStation procura
    CHECK(!hasText("Main Menu"));
    CHECK_EQ(blocked(), 0u);

    tap(VK_F7);  // não é a tecla do menu em nenhum port
    run(200);
    CHECK(!hasText("Main Menu"));
    tap(openKey);
    run(400);
    CHECK(hasText("Main Menu"));
    CHECK(blocked() != 0);
    to("Player");
    shot(argc > 6 ? fs::path(argv[6]).filename().c_str() : L"");
    tap(openKey);
    run(500);
    CHECK(!hasText("Main Menu"));

    // Pelo controle, com o atalho que o VIceStation gravou
    key(VK_GAMEPAD_LEFT_SHOULDER, TRUE);
    run(30);
    key(VK_GAMEPAD_DPAD_UP, TRUE);
    run(300);
    key(VK_GAMEPAD_DPAD_UP, FALSE);
    key(VK_GAMEPAD_LEFT_SHOULDER, FALSE);
    run(300);
    CHECK(hasText("Main Menu"));
    tap(VK_GAMEPAD_B);
    run(500);
    CHECK(!hasText("Main Menu"));
    CHECK_EQ(blocked(), 0u);

    // O launcher troca o atalho com o jogo aberto
    writeFileAtomic(data / L"vicestation.ini", "stamp=1798600000000\nmenu_pad=RB+Down\n");
    run(1300);
    CHECK_EQ(IniFile::parse(read(ini)).get("menu_pad").value_or(""), "RB+Down");
    const IniFile kept = IniFile::parse(read(ini));
    CHECK_EQ(kept.get("language").value_or(""), "pt-BR");
    CHECK_EQ(kept.get("vicestation_language").value_or(""), "pt-BR");
    CHECK_EQ(kept.get("vicestation_pad").value_or(""), "LB+Up");
    CHECK_EQ(kept.get("antigo").value_or(""), "1");
    // Os lugares salvos na 0.5 passaram para a lista daqui, e o arquivo antigo ficou
    CHECK(read(data / L"bookmarks.txt").find("Spot 1|10.000|20.000|30.000|1.5000") != std::string::npos);
    CHECK_EQ(read(data / L"places.ini"), "1=10.000 20.000 30.000 1.500\n");

    // Teleporte: no telhado (42), e não na rua (5)
    tap(openKey);
    use("Teleport");
    set(kSimWaypoint, 1);
    use("Teleport to Waypoint");
    run(1200);
    CHECK_EQ(get(kSimHeight), 43);
    set(kSimHeight, -20);  // atravessou: volta para cima
    run(1500);
    CHECK_EQ(get(kSimHeight), 43);
    to("Arrive higher up");
    for (int i = 0; i < 5; i++) tap(VK_RIGHT);
    shot(L"e2e-teleporte.png");
    CHECK_EQ(IniFile::parse(read(ini)).get("vm.teleport_above").value_or(""), "5");
    use("Teleport to Waypoint");
    run(1200);
    CHECK_EQ(get(kSimHeight), 48);
    set(kSimWater, 60);  // um lago: na superfície, e não no fundo
    use("Teleport to Waypoint");
    run(1500);
    CHECK_EQ(get(kSimHeight), 65);
    set(kSimWater, 0);
    set(kSimNoGround, 1);  // fora do mapa: de volta a onde estava
    use("Teleport to Waypoint");
    run(11500);
    CHECK_EQ(get(kSimHeight), 65);
    set(kSimNoGround, 0);
    tap(VK_BACK);

    // VIce Codex
    use("VIce Codex guide");
    use("Share my position");
    run(1200);
    CHECK(std::regex_search(read(data / L"live.json"), std::regex("^\\{\"format\":1,\"time\":\\d+,\"x\":[-\\d.]+,\"y\":[-\\d.]+,\"z\":[-\\d.]+,\"heading\":[-\\d.]+\\}\n$")));
    use("Safe codes");
    shot(L"e2e-cofres.png");
    tap(VK_BACK);
    use("Watches");
    use("Go to the closest one");
    run(1500);
    CHECK_EQ(get(kSimHeight), 48);
    use("Show the ones around me");
    shot(L"e2e-codex.png");
    tap(VK_BACK);
    use("Share my position");
    run(1200);
    CHECK(!fs::exists(data / L"live.json"));
    tap(VK_BACK);

    // Honra: escolher não muda nada; o Enter muda na hora, e só a do Jason
    use("Player");
    shot(L"e2e-jogador.png");
    use("Jason & Lucia");
    use("Criminal Profile");
    set(kSimBreaksJason, 3);
    CHECK_EQ(get(kSimHonorJason), 0);
    to(std::regex_replace(shown("%s's Profile"), std::regex("%s"), "Jason"));
    for (int i = 0; i < 3; i++) tap(VK_RIGHT);
    CHECK_EQ(get(kSimHonorJason), 0);
    tap(VK_RETURN);
    CHECK_EQ(get(kSimHonorJason), -85);
    CHECK_EQ(get(kSimBreaksJason), 0);
    CHECK_EQ(get(kSimHonorLucia), 0);
    use(std::regex_replace(shown("Lock %s's Profile"), std::regex("%s"), "Jason"));
    set(kSimHonorJason, 3);
    run(1300);
    CHECK_EQ(get(kSimHonorJason), -85);
    shot(L"e2e-honra.png");
    tap(VK_BACK);
    tap(VK_BACK);
    tap(VK_BACK);

    // Veículo criado pela lista
    const int before = vehicles();
    use("Spawner");
    use("Vehicle Spawner");
    shot(L"e2e-veiculos.png");
    tap(VK_BACK);
    tap(VK_BACK);
    CHECK_EQ(vehicles(), before);
    for (const char* page : {"Weapons", "Vehicle", "Music", "World", "Visuals", "Creator & Freecam", "Spooner", "Sandbox", "Settings"}) {
        use(page);
        CHECK(!hasText("Main Menu"));
        shot((L"e2e-" + fs::path(page).wstring() + L".png").c_str());
        tap(VK_BACK);
        CHECK(hasText("Main Menu"));
    }

    // Recarregar os plugins (Insert, no ViceHook)
    tap(openKey);
    unload();
    run(50);
    asi = LoadLibraryW((mods / L"copia" / L"VIceMenu.asi").c_str());
    run(300);
    tap(openKey);
    run(400);
    CHECK(hasText("Main Menu"));
    CHECK_EQ(IniFile::parse(read(ini)).get("vm.teleport_above").value_or(""), "5");
    CHECK(read(data / L"bookmarks.txt").find("Spot 1") == read(data / L"bookmarks.txt").rfind("Spot 1"));  // não duplicou

    unload();
    FreeLibrary(hook);
    DestroyWindow(window);
    const int result = finish("e2e");
    std::error_code ignored;
    if (!result) fs::remove_all(mods, ignored);
    else wprintf(L"pasta: %s\n", mods.c_str());
    return result;
}
