#include "vice/codex.h"

#include <cmath>
#include <ctime>
#include <filesystem>
#include <iterator>
#include <set>

#include "core/files.h"

namespace vice {

namespace {

struct CodexKind { const char* id; const char* name; };
struct CodexPlace { int kind; const char* name; float x, y; };
struct CodexCode { const char* name; const char* area; const char* codes; };
#include "vice/codex_data.inc"

// Na ordem das categorias de tools/make_codex.py. As traduções estão em data/VIceMenu/locales.
constexpr const char* kKinds[] = {
    "Secrets and easter eggs",
    "Vice City portal (2002)",
    "Gang operations",
    "Banks and vaults",
    "Safes",
    "Loan sharks",
    "Smash and grab",
    "Stores to rob",
    "Fences and Pay 'n' Spray",
    "Kitty Litter labs",
    "Weapons to pick up",
    "Yellow boxes",
    "Cocaine flamingos",
    "Trading cards",
    "SCOOP containers",
    "WAiNK photos",
    "Magazines, books and comics",
    "Underwater discoveries",
    "Unique playlists",
    "Doubloons",
    "Luxury watches",
    "Clothes to pick up",
    "Hidden packages",
    "Meteorites",
    "Treasures",
    "Messages in bottles",
    "Book swaps",
    "1010 murals",
    "Ahol street art",
    "Special vehicles",
    "Meditation spots",
    "Basketball hoops",
    "Stunt jumps",
    "Races",
    "Drone races",
    "Shooting ranges",
    "Arcades, pool and mini golf",
    "BASE jumps and skydiving",
    "Fishing spots",
    "Hunting",
    "Bret's targets",
    "Leisure and sport",
    "Safehouses",
    "Shops and services",
    "Landmarks",
};
static_assert(std::size(kKinds) == std::size(kCodexKinds));

constexpr float kReach = 400;
constexpr int kMostShown = 20;

int g_above = 0;
bool g_share = false, g_shared = false;
int g_guide = -1;                      // categoria marcada na tela
bool g_shown[std::size(kKinds)] = {};  // a chave de cada página
std::set<size_t> g_been;
double g_next = 0;

std::wstring settingsPath() { return util::dataDir() + L"settings.ini"; }
std::filesystem::path livePath() { return util::dataDir() + L"live.json"; }

void keep(const char* key, int value) {
    util::Ini ini;
    ini.load(settingsPath());
    ini.seti(key, value);
    ini.save(settingsPath(), nullptr);
}

void go(size_t at) {
    teleport::Request request;
    request.to = game::vec(kCodexPlaces[at].x, kCodexPlaces[at].y, 0);
    request.label = kCodexPlaces[at].name;
    if (teleport::go(request)) g_been.insert(at);
}

void goNearest(int kind) {
    const Vector3 here = game::coords(game::mover());
    size_t best = std::size(kCodexPlaces);
    float least = 0;
    for (size_t at = 0; at < std::size(kCodexPlaces); at++) {
        const CodexPlace& place = kCodexPlaces[at];
        if (place.kind != kind || g_been.count(at)) continue;
        const float away = std::hypot(place.x - here.x, place.y - here.y);
        if (best == std::size(kCodexPlaces) || away < least) best = at, least = away;
    }
    if (best == std::size(kCodexPlaces)) return util::notify("You have been to all of them since the game opened");
    go(best);
}

}  // namespace

// Uma vez só. O places.ini fica onde está.
void carryOver() {
    util::Ini ini;
    ini.load(settingsPath());
    if (ini.geti("vm.carried", 0)) return;
    if (ini.get("menu_key").empty() && !ini.get("vm.menu_key").empty()) ini.set("menu_key", ini.get("vm.menu_key"));
    const std::wstring bookmarks = util::dataDir() + L"bookmarks.txt";
    std::string added;
    for (const std::string& line : util::readLines(util::dataDir() + L"places.ini")) {
        int number;
        float x, y, z, heading;
        if (sscanf_s(line.c_str(), "%d=%f %f %f %f", &number, &x, &y, &z, &heading) == 5) added += util::fmt("Spot %d|%.3f|%.3f|%.3f|%.4f\n", number, x, y, z, heading);
    }
    if (!added.empty()) {
        std::string all;
        for (const std::string& line : util::readLines(bookmarks)) all += line + "\n";
        if (!util::writeFile(bookmarks, all + added)) return;  // tenta de novo na próxima vez
    }
    ini.seti("vm.carried", 1);
    ini.save(settingsPath(), nullptr);
}

void load() {
    util::Ini ini;
    ini.load(settingsPath());
    g_share = ini.geti("vm.share_live", 0) != 0;
    g_above = std::max(0, std::min(100, ini.geti("vm.teleport_above", 0)));
}

float arriveAbove() { return static_cast<float>(g_above); }

void addTeleportRows(ui::Menu& page) {
    page.integer("Arrive higher up", &g_above, 0, 100, 1, "%d m",
                 "Metres above the roof, road or water at the marked place or a listed one. You fall from there: 0 lands you standing.",
                 [] { keep("vm.teleport_above", g_above); })
        .noSave();
}

int buildCodex() {
    const int codes = ui::create("Safe codes", "vice_codex");
    ui::get(codes).remember = false;
    ui::get(codes).rebuild = [](ui::Menu& m) {
        for (const CodexCode& code : kCodexCodes) m.info(code.name, code.area, [text = std::string(code.codes)] { return text; });
    };
    int pages[std::size(kKinds)];
    for (int kind = 0; kind < static_cast<int>(std::size(kKinds)); kind++) {
        const int id = pages[kind] = ui::create(kKinds[kind], "vice_codex");
        ui::get(id).remember = false;
        ui::get(id).rebuild = [kind](ui::Menu& m) {
            m.action("Go to the closest one", "Each time, the next one you haven't been to since the game opened.", [kind] { goNearest(kind); });
            g_shown[kind] = g_guide == kind;
            m.toggle("Show the ones around me", &g_shown[kind], "Marks them on the screen, up to 400 metres away.", [kind] { g_guide = g_shown[kind] ? kind : -1; }).noSave();
            for (size_t at = 0; at < std::size(kCodexPlaces); at++)
                if (kCodexPlaces[at].kind == kind) m.action(kCodexPlaces[at].name, "", [at] { go(at); });
        };
    }
    const int codex = ui::create("VIce Codex guide", "vice_codex");
    ui::Menu& m = ui::get(codex);
    m.toggle("Share my position", &g_share, "Writes where you are to live.json, on this PC only, for VIce Codex to follow on its map.",
             [] { keep("vm.share_live", g_share); g_next = 0; }).noSave();
    m.link("Safe codes", codes, "");
    for (int kind = 0; kind < static_cast<int>(std::size(kKinds)); kind++) {
        int count = 0;
        for (const CodexPlace& place : kCodexPlaces) count += place.kind == kind;
        m.link(kKinds[kind], pages[kind], "").val([count] { return std::to_string(count); });
    }
    return codex;
}

void stopSharing() {
    if (!g_shared) return;
    std::error_code ignored;
    std::filesystem::remove(livePath(), ignored);
    g_shared = false;
}

// O formato está em docs/INTEGRACAO.md.
void tick(double now) {
    if (now < g_next) return;
    g_next = now + 1;
    if (!g_share) return stopSharing();
    const Entity entity = game::mover();
    if (!game::exists(entity)) return;
    const Vector3 at = game::coords(entity);
    g_shared = vicemenu::writeFileAtomic(livePath(), util::fmt("{\"format\":1,\"time\":%lld,\"x\":%.2f,\"y\":%.2f,\"z\":%.2f,\"heading\":%.3f}\n",
                                                             static_cast<long long>(_time64(nullptr)), at.x, at.y, at.z, game::heading(entity))) || g_shared;
}

void draw() {
    if (g_guide < 0 || ui::hidden()) return;
    const Vector3 from = game::coords(game::mover());
    int shown = 0;
    for (const CodexPlace& place : kCodexPlaces) {
        if (place.kind != g_guide) continue;
        const float away = std::hypot(place.x - from.x, place.y - from.y);
        float x = 0, y = 0;
        if (away > kReach || !game::worldToScreen(game::vec(place.x, place.y, from.z + 1), &x, &y)) continue;
        ui::rect(x - ui::PX(5), y - ui::PY(5), ui::PX(10), ui::PY(10), ui::accent2());
        const std::string text = util::fmt("%s  %.0f m", place.name, away);
        ui::text(text, x + ui::PX(1), y - ui::PY(17), 0.0157f, 0x000000C0, 1);
        ui::text(text, x, y - ui::PY(18), 0.0157f, 0xFFFFFFFF, 1);
        if (++shown == kMostShown) return;
    }
}

}  // namespace vice
