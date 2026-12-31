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
    // A execução do F2 finge um ViceHook 0.3.x, que não tem as funções de dinheiro e armas: troca o nome delas.
    const bool oldHook = parseMenuKey(fs::path(argv[5]).string()) == VK_F2;
    std::string hookFile;
    readFile(argv[2], hookFile);
    if (oldHook)
        for (const std::string name : {"moneyAdd", "moneyGet", "giveWeapon"}) {
            const size_t at = hookFile.find('\0' + name + '\0');
            CHECK(at != std::string::npos);
            if (at != std::string::npos) hookFile[at + name.size()] = '_';
        }
    CHECK(writeFileAtomic(mods / L"ViceHook.dll", hookFile));
    fs::copy_file(argv[1], mods / L"copia" / L"VIceMenu.asi");  // como no ViceHook, o .asi roda de outra pasta
    // Um arquivo como o que o launcher e o menu antigo deixam
    writeFileAtomic(ini, "language=pt-BR\nvicestation_language=pt-BR\nvm.animations=0\nmenu_pad=LB+Up\nvicestation_pad=LB+Up\ntheme=3\nantigo=1\n");

    HWND window = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"STATIC", L"", WS_POPUP, -8000, -8000, 1920, 1080, nullptr, nullptr, nullptr, nullptr);
    ShowWindow(window, SW_SHOWNOACTIVATE);

    HMODULE hook = LoadLibraryW((mods / L"ViceHook.dll").c_str());
    HMODULE asi = LoadLibraryW((mods / L"copia" / L"VIceMenu.asi").c_str());
    CHECK(hook && asi);
    if (!hook || !asi) return finish("e2e");
    auto key = reinterpret_cast<SimKey>(GetProcAddress(hook, "simKey"));
    auto keyAlt = [&, simAlt = reinterpret_cast<SimKey>(GetProcAddress(hook, "simAltKey"))](int vk) { simAlt(vk, TRUE); simAlt(vk, FALSE); };
    auto step = reinterpret_cast<SimFrame>(GetProcAddress(hook, "simFrame"));
    auto blocked = reinterpret_cast<SimBlocked>(GetProcAddress(hook, "simBlocked"));
    auto hasText = reinterpret_cast<SimHasText>(GetProcAddress(hook, "simHasText"));
    auto snapshot = reinterpret_cast<SimSnapshot>(GetProcAddress(hook, "simSnapshot"));
    auto run = [&](int ms) { for (const ULONGLONG until = GetTickCount64() + ms; GetTickCount64() < until; Sleep(8)) step(); };
    auto steps = [&](int frames) { while (frames-- > 0) step(); };
    auto tap = [&](int vk) { key(vk, TRUE); steps(4); key(vk, FALSE); steps(4); };
    auto read = [&](const fs::path& path) { std::string text; readFile(path, text); return text; };
    auto shot = [&](const wchar_t* name) {  // só na execução que recebeu a imagem
        if (argc > 6) CHECK(snapshot((fs::path(argv[6]).parent_path() / name).c_str(), 1920, 1080));
    };
    // Anda até a linha em que o texto de ajuda aparece (o começo dele: a tela quebra em linhas). Cada linha usada no teste tem um texto só dela.
    auto moveTo = [&](const char* help) {
        // Sem esperar entre os toques: cada um leva dois quadros.
        for (int i = 0; i < 60 && !hasText(help); i++) {
            key(VK_DOWN, TRUE);
            step();
            key(VK_DOWN, FALSE);
            step();
        }
        CHECK(hasText(help));
    };
    // Pelo nome, para não depender da ordem dos itens
    auto selected = reinterpret_cast<SimHasText>(GetProcAddress(hook, "simSelected"));
    auto to = [&](const char* name) {
        for (int i = 0; i < 90 && !selected(name); i++) {
            key(VK_DOWN, TRUE);
            step();
            key(VK_DOWN, FALSE);
            step();
        }
        if (!selected(name)) printf("não achou o item: %s\n", name);
        CHECK(selected(name));
    };
    auto use = [&](const char* name) { to(name); tap(VK_RETURN); run(80); };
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
    tap(VK_GAMEPAD_DPAD_UP);  // Sobre, a última; Configurações vem antes
    tap(VK_GAMEPAD_DPAD_UP);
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
    moveTo("Cambia a Jason o a");
    tap(VK_RETURN);
    CHECK(hasText("Personajes"));
    to("Niko Bellic");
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
    use("Vehículos");
    use("Superautos");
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
    use("Personajes");
    use("Volver a mi");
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
    moveTo("Cambia a Jason o a");
    tap(VK_RETURN);
    tap(VK_RETURN);
    run(100);
    CHECK_EQ(playerModel(), own);
    CHECK_EQ(people(), before);
    // Uma missão troca o jogador sozinha: o modelo some e o menu esquece a troca
    use("Niko Bellic");
    CHECK_EQ(playerModel(), niko);
    set(kSimStorySwap, 2);
    run(700);
    CHECK_EQ(people(), before);
    use("Volver a mi");
    CHECK(hasText("Ya eres tu personaje"));

    // As páginas novas, cada uma a partir do menu principal
    auto get = reinterpret_cast<SimGet>(GetProcAddress(hook, "simGet"));
    tap(VK_BACK);
    auto enter = [&](const char* help) { moveTo(help); tap(VK_RETURN); run(60); };
    CHECK(get(kSimTrackersOff) >= 8);  // os carros criados lá em cima saíram sem rastreador

    enter("Invencible, vida, resistencia");
    tap(VK_RETURN);
    run(50);
    CHECK_EQ(get(kSimInvincible), 1);
    shot(L"e2e-jogador.png");
    tap(VK_RETURN);
    run(50);
    CHECK_EQ(get(kSimInvincible), 0);
    tap(VK_BACK);

    enter("Perder a la policía, elegir");
    moveTo("Luego usa una de las dos");
    tap(VK_RIGHT);
    tap(VK_DOWN);
    tap(VK_RETURN);
    run(50);
    CHECK_EQ(get(kSimStars), 4);
    tap(VK_DOWN);
    tap(VK_RETURN);  // travar
    set(kSimStars, 1);
    run(400);
    CHECK_EQ(get(kSimStars), 4);
    shot(L"e2e-procurado.png");
    moveTo("No recibes estrellas");
    tap(VK_RETURN);  // "nunca" vence a trava
    run(400);
    CHECK_EQ(get(kSimStars), 0);
    CHECK_EQ(get(kSimMaxStars), 0);
    tap(VK_RETURN);
    run(400);
    CHECK_EQ(get(kSimMaxStars), 5);
    CHECK_EQ(get(kSimStars), 4);  // a trava continuava ligada
    moveTo("Quita todas tus estrellas");
    tap(VK_RETURN);
    run(400);
    CHECK_EQ(get(kSimStars), 0);
    tap(VK_BACK);

    enter("Cartera, escondite y banco");
    CHECK_EQ(hasText("$150"), oldHook ? FALSE : TRUE);
    use("Añadir a la cartera");
    CHECK_EQ(get(kSimWallet), oldHook ? 150 : 1150);
    CHECK(hasText(oldHook ? "Esto necesita un ViceHook.dll" : "El saldo cambia"));
    moveTo("Añade o quita lo que falte");
    tap(VK_RETURN);
    run(60);
    CHECK_EQ(get(kSimWallet), oldHook ? 150 : 1000);
    shot(L"e2e-dinheiro.png");
    tap(VK_BACK);

    // Honra: escolher não muda nada; o Enter muda na hora, e só a do Jason
    enter("El perfil criminal de Jason");
    set(kSimBreaksJason, 3);
    to("Perfil");
    tap(VK_LEFT);  // de Profissional para Irrecuperável, dando a volta
    tap(VK_LEFT);
    CHECK_EQ(get(kSimHonorJason), 0);
    tap(VK_RETURN);
    CHECK_EQ(get(kSimHonorJason), -85);
    CHECK_EQ(get(kSimBreaksJason), 0);
    CHECK(hasText("Jason: Psicópata (-85)"));
    CHECK_EQ(get(kSimHonorLucia), 0);
    use("Bloquear el perfil");
    set(kSimHonorJason, 3);
    run(1200);
    CHECK_EQ(get(kSimHonorJason), -85);
    shot(L"e2e-honra.png");
    tap(VK_UP);
    tap(VK_RIGHT);  // com a trava, a nota nova passa a ser a travada
    run(1200);
    CHECK_EQ(get(kSimHonorJason), -84);
    use("Bloquear el perfil");
    set(kSimHonorJason, 3);
    run(1200);
    CHECK_EQ(get(kSimHonorJason), 3);
    tap(VK_BACK);

    enter("Todas las armas");
    tap(VK_RETURN);
    run(100);
    CHECK_EQ(get(kSimWeapons), oldHook ? 0 : 69);
    shot(L"e2e-armas.png");
    tap(VK_BACK);

    enter("El lugar marcado");
    tap(VK_RETURN);
    run(60);
    CHECK(hasText("Marca primero un lugar"));
    set(kSimWaypoint, 1);
    tap(VK_RETURN);
    run(900);
    CHECK_EQ(get(kSimHeight), 43);  // no telhado (42), e não na rua (5)
    set(kSimHeight, -20);  // atravessou: volta para cima
    run(900);
    CHECK_EQ(get(kSimHeight), 43);
    to("Llegar más arriba");
    for (int i = 0; i < 5; i++) tap(VK_RIGHT);
    use("Ir al lugar marcado");
    run(900);
    CHECK_EQ(get(kSimHeight), 48);
    set(kSimWater, 60);  // um lago: na superfície, e não no fundo
    tap(VK_RETURN);
    run(900);
    CHECK_EQ(get(kSimHeight), 65);
    set(kSimWater, 0);
    tap(VK_RETURN);
    run(900);
    set(kSimNoGround, 1);  // fora do mapa: de volta a onde estava
    tap(VK_RETURN);
    run(11200);
    CHECK_EQ(get(kSimHeight), 48);
    CHECK(hasText("No había suelo"));
    set(kSimNoGround, 0);
    moveTo("Sirve para pasar una puerta");
    use("Guardar este lugar");
    CHECK(hasText("Lugar 1 guardado."));
    CHECK(read(data / L"places.ini").rfind("1=", 0) == 0);
    shot(L"e2e-teleporte.png");
    tap(VK_BACK);

    enter("Hora, clima, tráfico");
    CHECK(hasText("00:00"));
    shot(L"e2e-mundo.png");
    tap(VK_BACK);
    run(700);

    // O que veio depois, para igualar o menu antigo. A partir daqui, sempre do menu principal.
    set(kSimSeat, 0);
    enter("Autos, motos, barcos");
    use("Placa");
    for (const char c : std::string("VICE 26")) tap(c);
    CHECK(hasText("VICE 26"));
    tap(VK_BACK);  // apaga uma letra: só com o campo vazio volta
    CHECK(hasText("VICE 2"));
    CHECK(!hasText("VICE 26"));
    tap('6');
    use("Listo");
    use("Superautos");
    tap(VK_RETURN);
    run(100);
    const int stock = get(kSimParts);
    CHECK(stock > 0);
    CHECK_EQ(get(kSimPlateLength), 7);
    tap(VK_BACK);
    use("Controles y ajustes");
    to("Velocidad máxima");
    tap(VK_RIGHT);
    run(60);
    CHECK_EQ(get(kSimTopSpeed), 125);
    use("Quitar este vehículo");
    run(300);
    CHECK_EQ(get(kSimParts), -1);
    tap(VK_BACK);
    use("Superautos");
    tap(VK_RETURN);
    run(100);
    tap(VK_BACK);
    use("Taller");
    CHECK(hasText("Color principal"));
    to("Color principal");
    tap(VK_RIGHT);
    run(60);
    CHECK_EQ(get(kSimPaint), 0x0A0A0A);
    shot(L"e2e-oficina.png");
    use("Piezas de carrocería");
    tap(VK_RETURN);
    run(60);
    CHECK_EQ(get(kSimParts), stock + 1);  // uma peça de carroceria
    shot(L"e2e-pecas.png");
    tap(VK_BACK);
    use("Deshacer mis cambios");
    CHECK_EQ(get(kSimParts), stock);
    use("Ruedas");
    tap(VK_RETURN);
    run(60);
    CHECK_EQ(get(kSimParts), stock + 1);  // uma roda
    shot(L"e2e-rodas.png");
    tap(VK_BACK);
    tap(VK_BACK);
    use("Vehículos guardados");
    use("Guardar este vehículo");
    CHECK(read(data / L"garage.ini").rfind("1=", 0) == 0);
    CHECK_EQ(hasText("(1)"), TRUE);
    tap(VK_DOWN);
    tap(VK_RETURN);  // cria o guardado, com a roda dele
    run(150);
    CHECK_EQ(get(kSimParts), stock + 1);
    shot(L"e2e-garagem.png");
    tap(VK_BACK);
    use("Crear por nombre");
    for (const char c : std::string("CS")) tap(c);
    key(VK_OEM_MINUS, TRUE); steps(2); key(VK_OEM_MINUS, FALSE);
    for (const char c : std::string("HITMAN")) tap(c);
    CHECK(hasText("cs_hitman"));
    const int crowd = people();
    use("Como persona o animal");
    run(100);
    CHECK_EQ(people(), crowd + 1);
    use("Listo");
    tap(VK_BACK);

    const int shown = get(kSimPeopleShown), living = people();
    enter("Guardaespaldas, peatones");
    use("Llamar a un guardaespaldas");
    CHECK_EQ(people(), living + 1);
    CHECK_EQ(get(kSimPeopleShown), shown + 1);  // visível: o jogo cria escondido
    shot(L"e2e-pessoas.png");
    use("Despedir a los guardaespaldas");
    CHECK_EQ(people(), living);

    // Inspetor: a pessoa mais perto, copiada, guardada e criada de novo
    use("Inspector");
    use("Elegir a quien esté más cerca");
    CHECK(hasText("Modelo"));
    use("Clonar");
    run(60);
    CHECK_EQ(people(), living + 1);
    shot(L"e2e-inspetor.png");
    use("Guardar a esta persona");
    CHECK(read(data / L"people.ini").rfind("1=", 0) == 0);
    tap(VK_BACK);
    use("Personas guardadas");
    use("Persona 1");
    CHECK_EQ(people(), living + 2);
    tap(VK_BACK);
    use("Animales");
    use("Todos los animales");
    use("Mamíferos");
    tap(VK_RETURN);
    run(100);
    CHECK_EQ(people(), living + 3);
    tap(VK_BACK);
    tap(VK_BACK);
    tap(VK_BACK);
    tap(VK_BACK);

    enter("Coloca cosas en el mundo");
    use("Todos los objetos");
    use("Muebles");
    tap(VK_RETURN);
    run(100);
    CHECK_EQ(get(kSimObjects), 1);
    shot(L"e2e-objetos.png");
    tap(VK_BACK);
    tap(VK_BACK);
    use("Montajes guardados");
    use("Guardar los objetos");
    use("Montaje 1");
    CHECK_EQ(get(kSimObjects), 2);
    tap(VK_BACK);
    use("Quitar el último");
    use("Quitar el último");
    CHECK_EQ(get(kSimObjects), 0);
    tap(VK_BACK);

    // Modo de arma: o primeiro depois do normal é o explosivo
    enter("Todas las armas");
    moveTo("Lo que hacen tus disparos");
    tap(VK_RIGHT);
    set(kSimShooting, 1);
    run(200);
    set(kSimShooting, 0);
    CHECK(get(kSimExplosions) > 0);
    tap(VK_LEFT);
    tap(VK_BACK);

    enter("Meteoros, tornado");
    const int blasts = get(kSimExplosions);
    tap(VK_RIGHT);
    run(900);
    CHECK(get(kSimExplosions) > blasts);
    tap(VK_LEFT);
    to("Gravedad");
    tap(VK_LEFT);
    run(60);
    CHECK_EQ(get(kSimGravity), 88);
    tap(VK_RIGHT);
    run(60);
    CHECK_EQ(get(kSimGravity), 98);
    shot(L"e2e-efeitos.png");
    tap(VK_BACK);

    enter("Velocímetro, mira, panel");
    const char* const screens[] = {"Velocímetro", "Mira", "Panel de información", "Radar", "Marcar personas", "Marcar vehículos"};
    for (const char* name : screens) use(name);
    run(100);
    CHECK(hasText("km/h"));
    CHECK(hasText("FPS"));
    CHECK(hasText("1 m"));
    shot(L"e2e-tela.png");
    use("Grabación limpia");
    tap(openKey);
    run(400);
    CHECK(!hasText("FPS"));  // com o menu fechado, nada na tela
    tap(openKey);
    run(100);
    CHECK(hasText("FPS"));
    enter("Velocímetro, mira, panel");  // reabre no menu principal
    use("Grabación limpia");
    for (const char* name : screens) use(name);
    tap(VK_BACK);

    // O visual inteiro, guardado e vestido de novo
    enter("Cambia a Jason o a");
    use("Looks guardados");
    use("Guardar mi look");
    CHECK(read(data / L"looks.ini").rfind("1=", 0) == 0);
    set(kSimWorn, 1);
    use("Look 1");
    CHECK(hasText("Prendas puestas: 3 de 3."));
    CHECK_EQ(get(kSimWorn), 3);
    shot(L"e2e-visuais.png");
    tap(VK_BACK);
    tap(VK_BACK);

    // O guia do VIce Codex
    enter("Coleccionables, cajas fuertes");
    use("Compartir mi posición");
    run(1200);
    CHECK(read(data / L"live.json").find("\"format\":1") != std::string::npos);
    use("Compartir mi posición");
    run(1200);
    CHECK(!fs::exists(data / L"live.json"));
    shot(L"e2e-guia.png");
    use("Códigos de cajas");
    CHECK(hasText("Kingpin Bowling"));
    shot(L"e2e-codigos.png");
    tap(VK_BACK);
    use("Tesoros");
    use("Ir al más cercano");
    run(300);
    shot(L"e2e-tesouros.png");
    tap(VK_BACK);
    tap(VK_BACK);

    // Os guardados todos continuam nos arquivos
    for (const wchar_t* name : {L"garage.ini", L"people.ini", L"builds.ini", L"looks.ini"}) CHECK(fs::exists(data / name));

    // Busca: digitar, achar, usar ali mesmo e pôr nos favoritos
    enter("Encuentra cualquier cosa");
    for (const char c : std::string("INVENCI")) tap(c);
    CHECK(hasText("INVENCI"));
    to("Invencible");
    tap(VK_RETURN);
    run(60);
    CHECK_EQ(get(kSimInvincible), 1);
    tap(VK_RETURN);
    run(60);
    shot(L"e2e-busca.png");
    for (int i = 0; i < 8; i++) tap(VK_BACK);  // apaga as 7 letras e só então volta
    CHECK(hasText("Menú principal"));
    enter("Lo que marcaste");
    use("Añadir o quitar lo último");
    run(60);
    CHECK(read(data / L"favorites.txt").find("player|player.invincible") != std::string::npos);
    shot(L"e2e-favoritos.png");
    tap(VK_BACK);
    // Alt+1 usa o primeiro favorito, com o menu fechado
    tap(openKey);
    run(300);
    keyAlt('1');
    run(100);
    CHECK_EQ(get(kSimInvincible), 1);
    keyAlt('1');
    run(100);
    CHECK_EQ(get(kSimInvincible), 0);

    // O atalho trocado no VIceStation com o jogo aberto
    CHECK(writeFileAtomic(data / L"vicestation.ini", "stamp=1798600000000\nmenu_pad=LS+RS\n"));
    run(1900);
    CHECK_EQ(IniFile::parse(read(ini)).get("menu_pad").value_or(""), "LS+RS");
    CHECK_EQ(IniFile::parse(read(ini)).get("vm.never_wanted").value_or(""), "0");

    FreeLibrary(asi);
    FreeLibrary(hook);
    DestroyWindow(window);
    std::error_code ignored;
    fs::remove_all(mods, ignored);
    return finish("e2e");
}
