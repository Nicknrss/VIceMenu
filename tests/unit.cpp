// Configuração, atalho, textos e desenho, mais o VIceMenu.exe por dentro. Roda sem o jogo e sem o ViceHook.
//   unit <raiz do repositório> <um ViceHook.dll>
#include <windows.h>

#include <cmath>
#include <map>
#include <regex>
#include <set>

#include "check.h"
#include "config/ini.h"
#include "core/files.h"
#include "i18n/texts.h"
#include "input/shortcut.h"
#include "record_canvas.h"
#include "ui/theme.h"

using namespace vicemenu;
namespace fs = std::filesystem;

void appTests(const fs::path& temp, const fs::path& goodHook);  // unit_app.cpp

static std::map<std::string, std::string> entries(const fs::path& path) {
    std::string text;
    CHECK(readFile(path, text) == ReadResult::Ok);
    std::map<std::string, std::string> out;
    for (size_t at = 0; at < text.size();) {
        const size_t end = std::min(text.find('\n', at), text.size()), eq = text.find('=', at);
        if (text[at] != '#' && eq < end) out[text.substr(at, eq - at)] = text.substr(eq + 1, end - eq - 1);
        at = end + 1;
    }
    return out;
}

static std::multiset<std::string> formats(const std::string& text) {
    static const std::regex one("%%|%[-+#0]*\\d*(\\.\\d+)?(ll|l|z)?[diuoxXfFeEgGcs]");
    std::multiset<std::string> out;
    for (std::sregex_iterator it(text.begin(), text.end(), one), end; it != end; ++it) out.insert(it->str());
    return out;
}

// O menu: os nossos textos existem nos 8 idiomas, e nenhuma tradução pede valores que o inglês não pede.
static void menuLanguagesAreComplete(const fs::path& root) {
    const auto english = entries(root / "data/VIceMenu/locales/en-US.ini");
    std::string source;
    readFile(root / "data/VIceMenu/locales/en-US.ini", source);
    const size_t ours = source.find("# VIceMenu 0.6\n");
    CHECK(ours != std::string::npos);
    std::set<std::string> keys;
    static const std::regex key("(text\\.[0-9A-F]{16})=");
    for (std::sregex_iterator it(source.begin() + ours, source.end(), key), end; it != end; ++it) keys.insert((*it)[1]);
    CHECK(keys.size() > 40);
    for (const Language& language : languages()) {
        const auto texts = entries(root / "data/VIceMenu/locales" / (std::string(language.code) + ".ini"));
        for (const std::string& k : keys) CHECK(texts.count(k) && !texts.at(k).empty());
        for (const auto& [k, text] : texts) {
            const auto same = english.find(k);
            if (k.rfind("text.", 0) || same == english.end()) continue;
            const auto wanted = formats(same->second);
            for (const std::string& f : formats(text)) CHECK(wanted.count(f));
        }
    }
}

// O VIceMenu.exe: todos os idiomas têm as mesmas chaves.
static void exeLanguagesAreComplete(const fs::path& root) {
    const auto model = entries(root / "data/VIceMenu/lang/pt-BR.ini");
    CHECK(model.size() >= 15);
    for (const Language& language : languages()) {
        if (!strcmp(language.code, "en-US")) continue;
        const auto texts = entries(root / "data/VIceMenu/lang" / (std::string(language.code) + ".ini"));
        CHECK_EQ(texts.size(), model.size());
        for (const auto& [k, text] : model) CHECK(texts.count(k) && formats(texts.at(k)) == formats(text));
    }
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

int main(int argc, char** argv) {
    SetConsoleOutputCP(CP_UTF8);
    if (argc < 3) return 2;
    const fs::path temp = fs::temp_directory_path() / ("vicemenu-unit-" + std::to_string(GetCurrentProcessId()));
    fs::create_directories(temp);
    iniKeepsWhatIsNotOurs();
    shortcutFollowsTheContract();
    menuLanguagesAreComplete(argv[1]);
    exeLanguagesAreComplete(argv[1]);
    colorsAreReadable();
    textFits();
    roundShapesAreExact();
    appTests(temp, argv[2]);
    std::error_code ignored;
    fs::remove_all(temp, ignored);
    return finish("unit");
}
