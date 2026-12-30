// Configuração, atalho, entrada, navegação, textos e medidas da tela. Roda sem o jogo e sem o ViceHook.
//   unit <raiz do repositório> <um ViceHook.dll>
#include <windows.h>

#include <cmath>
#include <regex>
#include <set>

#include "check.h"
#include "config/settings.h"
#include "core/files.h"
#include "game/models.h"
#include "i18n/texts.h"
#include "record_canvas.h"
#include "ui/view.h"

using namespace vicemenu;
namespace fs = std::filesystem;

static fs::path g_root, g_temp;
void appTests(const fs::path& temp, const fs::path& goodHook);  // unit_app.cpp

static std::string slurp(const fs::path& path) {
    std::string text;
    readFile(path, text);
    return text;
}

static void iniKeepsWhatIsNotOurs() {
    const std::string source = "# do jogador\r\nmenu_pad = LB+Up\r\nold_menu_thing=7,8\r\n;menu_pad=x\r\n\r\n";
    IniFile ini = IniFile::parse(source);
    CHECK_EQ(ini.get("menu_pad").value_or(""), "LB+Up");
    CHECK(!ini.get("nada"));
    CHECK_EQ(ini.text(), source);
    ini.set("menu_pad", "RB+Down");
    ini.set("vm.size", "110");
    CHECK_EQ(ini.text(), "# do jogador\r\nmenu_pad=RB+Down\r\nold_menu_thing=7,8\r\n;menu_pad=x\r\nvm.size=110\r\n");
    CHECK_EQ(IniFile::parse("\xEF\xBB\xBFlanguage=pt-BR").get("language").value_or(""), "pt-BR");
    CHECK_EQ(IniFile::parse("").text(), "");
}

static void shortcutFollowsTheContract() {
    auto parsed = [](const char* text) { const auto s = Shortcut::parse(text); return s ? s->text() : std::string("inválido"); };
    CHECK_EQ(parsed("RB+Down"), "RB+Down");
    CHECK_EQ(parsed(" down + rb "), "RB+Down");
    CHECK_EQ(parsed("auto"), "RB+Down");
    CHECK_EQ(parsed("Right+Y+LB"), "LB+Y+Right");
    CHECK_EQ(parsed("View+Menu"), "View+Menu");
    for (const char* bad : {"", "RB", "RB+RB", "RB+Foo", "LB+RB+A+B", "RB+", "+"}) CHECK_EQ(parsed(bad), "inválido");
    CHECK_EQ(menuKeyName(defaultMenuKey("victory-amd.exe")), "F2");
    CHECK_EQ(menuKeyName(defaultMenuKey("Victory-NVIDIA.exe")), "F2");
    for (const char* exe : {"larp.exe", "vodka-continued.exe", "clancy.exe", "suspect-native.exe", "victory-suspect.exe", "tequila.exe"})
        CHECK_EQ(menuKeyName(defaultMenuKey(exe)), "F4");
    CHECK_EQ(parseMenuKey("f10"), VK_F10);
    CHECK_EQ(parseMenuKey("Q"), 0);
}

static void settingsSurviveBadValuesAndOtherWriters() {
    const Settings s = Settings::read(IniFile::parse("menu_pad=lixo\nlanguage=xx\nvm.size=900\nvm.theme=nenhum\nvm.menu_key=?"));
    CHECK_EQ(s.shortcut.text(), "RB+Down");
    CHECK_EQ(s.language, "en-US");
    CHECK_EQ(s.size, Settings::kMaxSize);
    CHECK_EQ(themeIndex(s.theme), 0);
    CHECK_EQ(s.menuKey, 0);

    const fs::path path = g_temp / L"configuração" / L"settings.ini";
    SettingsFile file(path);
    CHECK_EQ(file.load().size, 100);
    file.set("vm.size", "120", 10);
    CHECK(!file.due(10.1));
    CHECK(file.due(11));
    writeFileAtomic(path, "vicestation_pad=LB+Up\nmenu_pad=LB+Up\n");  // o VIceStation gravou nesse meio-tempo
    CHECK(file.save());
    CHECK_EQ(slurp(path), "vicestation_pad=LB+Up\nmenu_pad=LB+Up\nvm.size=120\n");

    HANDLE lock = CreateFileW(path.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    file.set("vm.size", "80", 20);
    CHECK(!file.save());
    CloseHandle(lock);
    CHECK_EQ(slurp(path), "vicestation_pad=LB+Up\nmenu_pad=LB+Up\nvm.size=120\n");
}

static int drain(Input& input) {
    int n = 0;
    for (NavEvent e; input.next(e);) n++;
    return n;
}

static void inputRepeatsAndOpens() {
    Input input;
    input.setMenuKey(VK_F4);
    input.onKey(VK_F4, false, true, 0);  // Alt+F4 é do Windows
    CHECK(!input.takeToggle());
    input.onKey(VK_F4, true, false, 0);
    input.onKey(VK_F4, false, false, 0);
    CHECK(input.takeToggle());
    CHECK(!input.takeToggle());
    CHECK(input.menuKeysHeld());
    input.onKey(VK_F4, true, false, 0);
    CHECK(!input.menuKeysHeld());

    input.onKey(VK_GAMEPAD_RIGHT_SHOULDER, false, false, 0);
    input.onKey(VK_GAMEPAD_DPAD_DOWN, false, false, 0);
    CHECK(input.takeToggle());
    CHECK(input.usingPad());
    input.update(5);
    CHECK_EQ(drain(input), 0);  // o direcional do atalho não anda no menu
    input.onKey(VK_GAMEPAD_RIGHT_SHOULDER, true, false, 5);
    input.onKey(VK_GAMEPAD_DPAD_DOWN, true, false, 5);

    input.onKey(VK_GAMEPAD_LEFT_TRIGGER, false, false, 6);  // mirando: não é o atalho
    input.onKey(VK_GAMEPAD_RIGHT_SHOULDER, false, false, 6);
    input.onKey(VK_GAMEPAD_DPAD_DOWN, false, false, 6);
    CHECK(!input.takeToggle());
    for (int vk : {VK_GAMEPAD_LEFT_TRIGGER, VK_GAMEPAD_RIGHT_SHOULDER, VK_GAMEPAD_DPAD_DOWN}) input.onKey(vk, true, false, 6);
    drain(input);

    input.onKey(VK_DOWN, false, false, 10);
    CHECK_EQ(drain(input), 1);
    input.update(10.2);
    CHECK_EQ(drain(input), 0);
    for (double t = 10.2; t < 11.2; t += 1 / 60.0) input.update(t);
    const int held = drain(input);
    CHECK(held >= 6 && held <= 10);
    for (double t = 11.2; t < 40; t += 1 / 30.0) { input.update(t); drain(input); }
    input.update(50);
    CHECK_EQ(drain(input), 0);  // sem o aviso de tecla solta, a repetição desiste
    input.onKey(VK_DOWN, true, false, 50);
    input.onKey(VK_RETURN, false, false, 60);
    input.update(62);
    CHECK_EQ(drain(input), 1);  // confirmar não repete
}

static void menuNavigates() {
    Menu menu;
    bool on = false;
    int choice = 0, runs = 0;
    double value = 5;
    std::string failed;
    menu.onError = [&](const std::string& item, const std::string&) { failed = item; };
    menu.define("a", {[] { return std::string("A"); }, [&](Page& p) {
        p.header("título");
        p.toggle("chave", "", [&] { return on; }, [&](bool v) { on = v; });
        p.list("lista", "", {"x", "y", "z"}, [&] { return choice; }, [&](int v) { choice = v; });
        p.number("número", "", 0, 10, 1, [&] { return value; }, [&](double v) { value = v; });
        p.header("outro");
        p.link("página", "", "b");
        p.action("quebra", "", [] { throw std::runtime_error("x"); });
        p.action("fecha", "", [&] { runs++; menu.close(); });
        p.action("reabre", "", [&] { runs++; menu.open("b"); });
    }});
    menu.define("b", {[] { return std::string("B"); }, [&](Page& p) { for (int i = 0; i < 30; i++) p.action("i" + std::to_string(i), "", [] {}); }});
    menu.define("vazia", {[] { return std::string("V"); }, [](Page& p) { p.header("nada"); }});
    auto label = [&] { return menu.current() ? menu.current()->label : std::string("-"); };
    auto press = [&](Nav nav, int repeat = 0) { menu.handle({nav, repeat}); };

    press(Nav::Accept);
    CHECK(!menu.isOpen());
    menu.open("a");
    CHECK_EQ(label(), "chave");
    CHECK_EQ(menu.selectableCount(), 7);
    press(Nav::Accept);
    CHECK(on);
    press(Nav::Left);
    CHECK(!on);
    press(Nav::Up, 1);
    CHECK_EQ(label(), "chave");  // segurando, para na ponta
    press(Nav::Up);
    CHECK_EQ(label(), "reabre");  // num toque, dá a volta
    press(Nav::Down);
    press(Nav::Down);
    press(Nav::Left);
    CHECK_EQ(choice, 2);
    press(Nav::Accept);
    CHECK_EQ(choice, 0);
    press(Nav::Down);
    for (int i = 0; i < 20; i++) press(Nav::Right, i);
    CHECK_EQ(value, 10.0);
    press(Nav::Left);
    CHECK_EQ(value, 9.0);
    press(Nav::Down);
    CHECK_EQ(label(), "página");
    press(Nav::Accept);
    CHECK_EQ(menu.title(), "B");
    CHECK_EQ(menu.depth(), 2);
    menu.setVisibleRows(10);
    for (int i = 0; i < 12; i++) press(Nav::Down);
    CHECK_EQ(menu.cursor(), 12);
    CHECK_EQ(menu.scroll(), 4);
    press(Nav::Back);
    CHECK_EQ(label(), "página");
    press(Nav::Down);
    press(Nav::Accept);
    CHECK_EQ(failed, "quebra");
    CHECK(menu.isOpen());
    press(Nav::Down);
    press(Nav::Accept);
    CHECK(!menu.isOpen());
    menu.open("a");
    CHECK_EQ(label(), "fecha");  // reabre onde estava
    press(Nav::Down);
    press(Nav::Accept);
    CHECK_EQ(menu.title(), "B");
    CHECK_EQ(runs, 2);
    menu.open("vazia");
    CHECK_EQ(menu.cursor(), -1);
    press(Nav::Down);
    press(Nav::Accept);
    press(Nav::Back);
    CHECK(!menu.isOpen());
}

static void modelsAreSound() {
    // Chaves vistas no jogo pela documentação do ViceHook
    CHECK_EQ(modelKey("player_story000_00"), 0x6B13B6B43F959856ull);
    CHECK_EQ(modelKey("player_story000_01"), 0xFBF1DAE41545B75Dull);
    CHECK_EQ(modelKey("prop_am_gurney_01a"), 0x69A90EE1885248A2ull);
    CHECK_EQ(modelKey("a_f_m_aa_corporate_formal_mixed_high_00"), 0x05FE32FB3876D61Dull);
    CHECK_EQ(modelKey("Banshee"), 0x4892BE1F9E76DE37ull);
    std::set<uint64_t> keys;
    size_t count = 0;
    int group = 0;
    for (const VehicleModel& v : vehicleModels()) {
        CHECK(v.group >= group && v.group < static_cast<int>(VehicleGroup::Count) && *v.name);
        group = v.group;
        keys.insert(modelKey(v.model));
        count++;
    }
    CHECK_EQ(group, static_cast<int>(VehicleGroup::Count) - 1);
    for (const auto& list : {knownPeople(), storyPeople()})
        for (const PersonModel& p : list) {
            CHECK(p.name[0] >= 'A' && p.name[0] <= 'Z');  // a página da história separa pela letra
            keys.insert(modelKey(p.model));
            count++;
        }
    for (const char* model : streetPeople()) keys.insert(modelKey(model)), count++;
    CHECK_EQ(keys.size(), count);
}

static void languagesAreComplete() {
    std::set<std::string> used;
    const std::regex call("tr\\(\"([^\"]+)\"");
    for (const auto& entry : fs::recursive_directory_iterator(g_root / "src")) {
        const std::string text = entry.is_regular_file() ? slurp(entry.path()) : std::string();
        for (std::sregex_iterator it(text.begin(), text.end(), call), end; it != end; ++it) used.insert((*it)[1]);
    }
    CHECK(used.size() > 25);
    const fs::path dir = g_root / "data" / "VIceMenu" / "lang";
    for (const Language& language : languages()) {
        CHECK(loadLanguage(dir, language.code));
        if (std::string(language.code) == "en-US") continue;
        for (const std::string& key : used) {
            if (tr(key.c_str(), "\x01") != "\x01") continue;
            std::cout << language.code << " sem " << key << "\n";
            CHECK(false);
        }
        CHECK(tr("notice.ready", "").find("{0}") != std::string::npos && tr("notice.ready", "").find("{1}") != std::string::npos);
        CHECK(tr("notice.failed", "").find("{0}") != std::string::npos);
        CHECK(tr("exe.on", "").find("{0}") != std::string::npos && tr("exe.on", "").find("{1}") != std::string::npos);
    }
    CHECK(!loadLanguage(g_temp, "pt-BR"));
    CHECK_EQ(tr("hint.back", "Back"), "Back");
    CHECK_EQ(fillIn("{1}-{0}", "a", "b"), "b-a");
}

static void colorsAreReadable() {
    for (const Theme& t : themes()) {
        for (Color back : {t.panelTop, t.panelEnd}) {
            for (Color ink : {t.text, t.muted, t.accent2, t.cool, t.warning}) CHECK(contrast(ink, back) >= 4.5);
        }
        CHECK(contrast(t.text, t.surface) >= 4.5);
        CHECK(contrast(t.muted, t.surface) >= 4.5);
        for (Color back : {t.selectedTop, t.selectedEnd}) CHECK(contrast(t.onSelected, back) >= 4.5);
        CHECK(contrast(t.onAccent, t.accent) >= 4.5);
    }
}

static void textFits() {
    RecordCanvas canvas(1920, 1080);
    const std::string text = "Configurações de aparência do veículo";
    CHECK_EQ(fit(canvas, text, 24, 5000), text);
    CHECK(canvas.textWidth(fit(canvas, text, 24, 200), 24) <= 200);
    CHECK_EQ(wrap(canvas, "um dois", 24, 5000, 3).size(), size_t(1));
    for (const char* sample : {"uma frase comprida que precisa de mais de uma linha para caber", "高对比度在电视上或阳光下更容易看清高对比度在电视上", "palavraenormesemnenhumespaçoparaquebrarnomeio"}) {
        const auto lines = wrap(canvas, sample, 24, 160, 3);
        CHECK(lines.size() > 1 && lines.size() <= 3);
        for (const std::string& line : lines) CHECK(canvas.textWidth(line, 24) <= 160);
    }
    wrap(canvas, "abc", 24, 1, 3);  // espaço nenhum: não pode travar
}

// A soma das áreas pintadas confere com a da forma, e nada passa dos limites nem se sobrepõe.
static void roundShapesAreExact() {
    for (float radius : {0.f, 4.f, 9.f, 17.f, 40.f}) {
        RecordCanvas canvas(200, 200);
        canvas.round(10, 20, 61, 34, radius, 0xFFFFFFFF);
        const float r = std::floor(std::min(radius, 17.f));
        double area = 0;
        std::set<std::pair<int, int>> pixels;
        size_t total = 0;
        for (const DrawCall& c : canvas.calls) {
            const int x = static_cast<int>(std::lround(c.x * 200)), y = static_cast<int>(std::lround(c.y * 200));
            const int w = static_cast<int>(std::lround(c.w * 200)), h = static_cast<int>(std::lround(c.h * 200));
            CHECK(x >= 10 && y >= 20 && x + w <= 71 && y + h <= 54);
            area += w * h * (c.color & 0xFF) / 255.0;
            total += static_cast<size_t>(w) * h;
            for (int i = 0; i < w; i++) for (int j = 0; j < h; j++) pixels.insert({x + i, y + j});
        }
        CHECK_EQ(pixels.size(), total);
        CHECK(std::fabs(area - (61 * 34 - (4 - 3.14159265) * r * r)) < 4);
    }
}

// Em qualquer tela e tamanho: dentro da janela, sem cobrir a mira nem o radar.
static void layoutStaysClear() {
    const int screens[][2] = {{1280, 720}, {1280, 800}, {1920, 1080}, {2560, 1440}, {3440, 1440}, {3840, 2160}, {1024, 768}};
    for (const auto& screen : screens) {
        for (int size = Settings::kMinSize; size <= Settings::kMaxSize; size += 5) {
            for (bool right : {false, true}) {
                RecordCanvas canvas(static_cast<float>(screen[0]), static_cast<float>(screen[1]));
                Menu menu;
                menu.define("m", {[] { return std::string("Uma página de nome muito comprido para caber na faixa do título"); }, [](Page& p) {
                    for (int i = 0; i < 40; i++)
                        p.list("Um item de nome comprido demais para a linha", std::string(300, 'a'), {"Um valor também muito comprido"}, [] { return 0; }, [](int) {});
                }});
                menu.open("m");
                MenuView view;
                Look look;
                look.scale = size / 100.f;
                look.rightSide = right;
                look.animations = false;
                view.draw(canvas, menu, look, 0);
                const Box box = view.bounds();
                CHECK(box.x >= 0 && box.x + box.w <= canvas.width());
                CHECK(right ? box.x > canvas.width() * 0.52f : box.x + box.w < canvas.width() * 0.48f);
                CHECK(box.y + box.h <= canvas.height() * 0.74f);
                for (const DrawCall& call : canvas.calls) {
                    if (call.kind != DrawCall::Text) continue;
                    const float width = canvas.textWidth(call.text, call.h * canvas.height());
                    const float left = call.x * canvas.width() - (call.align == 2 ? width : call.align == 1 ? width / 2 : 0);
                    CHECK(left >= box.x - 1 && left + width <= box.x + box.w + 1);
                }
            }
        }
    }
}

// Parado, o menu desenha sempre o mesmo: o ViceHook só repinta quando algo muda.
static void restsWhenIdle() {
    RecordCanvas canvas(1920, 1080);
    Menu menu;
    menu.define("m", {[] { return std::string("M"); }, [](Page& p) { p.action("a", "ajuda", [] {}); p.action("b", "", [] {}); }});
    menu.open("m");
    MenuView view;
    Look look;
    auto frame = [&] {
        canvas.calls.clear();
        view.draw(canvas, menu, look, 1 / 60.0);
        std::string all;
        for (const DrawCall& c : canvas.calls)
            all += std::to_string(c.x) + "," + std::to_string(c.y) + "," + std::to_string(c.h) + "," + std::to_string(c.color) + c.text + ";";
        return all;
    };
    CHECK(frame() != frame());
    for (int i = 0; i < 60; i++) frame();
    CHECK(frame() == frame());
    CHECK(canvas.calls.size() < 1500);
    menu.close();
    for (int i = 0; i < 60; i++) frame();
    CHECK(canvas.calls.empty());
}

int main(int argc, char** argv) {
    SetConsoleOutputCP(CP_UTF8);
    if (argc < 3) return 2;
    g_root = argv[1];
    g_temp = fs::temp_directory_path() / ("vicemenu-unit-" + std::to_string(GetCurrentProcessId()));
    fs::create_directories(g_temp);
    iniKeepsWhatIsNotOurs();
    shortcutFollowsTheContract();
    settingsSurviveBadValuesAndOtherWriters();
    inputRepeatsAndOpens();
    menuNavigates();
    modelsAreSound();
    languagesAreComplete();
    colorsAreReadable();
    textFits();
    roundShapesAreExact();
    layoutStaysClear();
    restsWhenIdle();
    appTests(g_temp, argv[2]);
    std::error_code ignored;
    fs::remove_all(g_temp, ignored);
    return finish("unit");
}
