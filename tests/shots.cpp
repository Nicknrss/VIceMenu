// As telas do README: o VIceMenu.asi compilado, em inglês, num ViceHook simulado. Quem as junta ao fundo é tools/make_shots.py.
//   shots <VIceMenu.asi> <ViceHook simulado> <pasta de dados> <pasta de saída>
#include <windows.h>

#include <cstdio>
#include <functional>

#include "core/files.h"
#include "fake_hook.h"

using namespace vicemenu;
namespace fs = std::filesystem;

int wmain(int argc, wchar_t** argv) {
    if (argc < 5) return 2;
    const fs::path mods = fs::temp_directory_path() / (L"vicemenu shots " + std::to_wstring(GetCurrentProcessId())), out = argv[4];
    fs::create_directories(mods);
    fs::create_directories(out);
    fs::copy(argv[3], mods / L"VIceMenu", fs::copy_options::recursive);
    fs::copy_file(argv[2], mods / L"ViceHook.dll");
    fs::copy_file(argv[1], mods / L"VIceMenu.asi");
    writeFileAtomic(mods / L"VIceMenu" / L"settings.ini", "language=en-US\nvicestation_language=en-US\nvm.animations=0\n");
    HWND window = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"STATIC", L"", WS_POPUP, -8000, -8000, 1920, 1080, nullptr, nullptr, nullptr, nullptr);
    ShowWindow(window, SW_SHOWNOACTIVATE);
    HMODULE hook = LoadLibraryW((mods / L"ViceHook.dll").c_str()), asi = LoadLibraryW((mods / L"VIceMenu.asi").c_str());
    if (!hook || !asi) return 1;
    const auto key = reinterpret_cast<SimKey>(GetProcAddress(hook, "simKey"));
    const auto step = reinterpret_cast<SimFrame>(GetProcAddress(hook, "simFrame"));
    const auto set = reinterpret_cast<SimSet>(GetProcAddress(hook, "simSet"));
    const auto selected = reinterpret_cast<SimHasText>(GetProcAddress(hook, "simSelected"));
    const auto overlay = reinterpret_cast<SimSnapshot>(GetProcAddress(hook, "simOverlay"));
    bool good = true;
    const auto run = [&](int ms) { for (const ULONGLONG until = GetTickCount64() + ms; GetTickCount64() < until; Sleep(8)) step(); };
    const auto tap = [&](int vk) { key(vk, TRUE); step(); key(vk, FALSE); step(); };
    const auto to = [&](const char* name) {
        for (int i = 0; i < 400 && !selected(name); i++) tap(VK_DOWN);
        if (!selected(name)) good = false, printf("não achou: %s\n", name);
    };
    const auto use = [&](const char* name) { to(name); tap(VK_RETURN); run(120); };
    const auto shot = [&](const wchar_t* name) { good = overlay((out / name).c_str(), 1920, 1080) && good; };

    run(12000);  // o aviso de que o menu está pronto já saiu da tela
    tap(VK_F4);
    run(100);
    to("Vehicles");
    shot(L"main.png");
    use("Vehicles");
    use("Supercars");
    tap(VK_DOWN);
    tap(VK_RETURN);
    run(300);
    shot(L"vehicles.png");
    tap(VK_BACK);
    use("Workshop");
    run(7000);
    to("Main color");
    for (int i = 0; i < 5; i++) tap(VK_RIGHT);
    run(100);
    shot(L"workshop.png");
    tap(VK_BACK);
    tap(VK_BACK);
    set(kSimSeat, 0);
    use("Characters");
    use("Niko Bellic");
    run(300);
    shot(L"characters.png");
    tap(VK_BACK);
    run(7000);
    use("Weapons");
    use("Give every weapon");
    run(200);
    shot(L"weapons.png");
    tap(VK_BACK);
    run(7000);
    use("VIce Codex guide");
    to("Treasures");
    shot(L"codex.png");

    FreeLibrary(asi);
    FreeLibrary(hook);
    DestroyWindow(window);
    std::error_code ignored;
    fs::remove_all(mods, ignored);
    return good ? 0 : 1;
}
