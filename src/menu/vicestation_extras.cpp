// VIceMenu (VIceStation 3.5.0): two pages asked for by VIceStation's players.
//
// Music: the station playing, from the vehicle's radio or the player's headphones on foot. What the game lets a plugin do with its radio today (the ViceHook native
// list for the game 1.0.2.1): read the station that is playing (GET_PLAYER_RADIO_STATION_INDEX, GET_RADIO_STATION_NAME),
// count the stations (GET_NUM_UNLOCKED_RADIO_STATIONS) and skip to the next song (SKIP_RADIO_FORWARD). No native that
// picks a station or a song is known in this build, so choosing the exact song is not offered: the page says so.
//
// Special Vehicles: the unique cars the game parks in gang hideouts, armoured, that are gone for good once sold
// (Gauntlet Hellfire, Zorrusso, Tempesta). Each one is spawned as the Vehicle Spawner spawns (its rules), armoured by
// the menu (bulletproof tyres, a strong body and axles, held while it exists), on the next of its model's own factory
// presets each time: the hideout car is one of them, so spawning it again goes through every look. Armour Vehicle You're
// In does the same for any car (the one found in Versions, for one).
//
// UI fiber (menu actions, tick); the spawn's callback runs on the worker fiber.
#include "menu.h"

#include <cstring>
#include <vector>

namespace vsx {
namespace {
constexpr uint64_t kStationIndex = 0x3F95236C1750883Bull;  // GET_PLAYER_RADIO_STATION_INDEX
constexpr uint64_t kStations = 0xAF1FE2180E9DF134ull;      // GET_NUM_UNLOCKED_RADIO_STATIONS
constexpr uint64_t kSkip = 0x71D163DA92244226ull;          // SKIP_RADIO_FORWARD
constexpr uint64_t kHasRadio = 0x0045375EEF69681Dull;      // DOES_PLAYER_VEH_HAVE_RADIO

struct Special {
    const char* model;
    const char* label;
};
constexpr Special kSpecials[] = {
    {"gauntlet4", "Gauntlet Hellfire (Armored)"},
    {"zorrusso", "Zorrusso (Armored)"},
    {"tempesta", "Tempesta (Armored)"},
};

std::vector<Vehicle> g_armored;  // what the menu armoured: held every second while it exists
double g_next = 0;

// In a vehicle, its radio; on foot, the headphones (the game reports their station through the same native).
int stationIndex() {
    if (!game::nativeOk(kStationIndex)) return -1;
    if (game::vehicle().valid() && game::nativeOk(kHasRadio) && !vh::invoke<BOOL>(kHasRadio)) return -1;
    const int i = vh::invoke<int>(kStationIndex);
    return i >= 0 && i < 254 ? i : -1;  // 255: the radio is off
}

std::string stationText() {
    const int i = stationIndex();
    if (i < 0) return i18n::tr("No music on (car radio or headphones)");
    // GET_RADIO_STATION_NAME (kStationName) gives a text-label hash in the game 1.0.2.1, not a string, and no native
    // turns a label hash into text: reading it as a pointer faulted on every frame the page was open (VIceStation 3.5.0,
    // thousands of exceptions in the game's log). The station's number is shown instead.
    return util::fmt(i18n::tr("Station %d").c_str(), i + 1);
}

void armour(const Vehicle& v) {
    if (!game::exists(v)) return;
    VEHICLE::SET_VEHICLE_TYRES_CAN_BURST(v, FALSE);
    VEHICLE::SET_VEHICLE_STRONG(v, TRUE);
    VEHICLE::SET_VEHICLE_HAS_STRONG_AXLES(v, TRUE);
    for (const Vehicle& x : g_armored)
        if (x == v) return;
    g_armored.push_back(v);
}

// The model's own kit presets, from data\vehicle_parts.txt (its first kit): the next one each spawn.
std::string setupFor(const Special& s) {
    const std::vector<vshop::Kit>& kits = vshop::kitsOf(s.model);
    vpresets::Setup out;
    out.name = s.label;
    if (!kits.empty()) out.presets = kits[0].presets;
    return out.presets.empty() ? std::string() : vpresets::encode(out);
}
}  // namespace

int buildMusic() {
    const int id = ui::create("Music", "vicestation_music");
    ui::get(id)
        .info("Station Playing", "The station playing now: the car radio, or your headphones on foot.", [] { return stationText(); })
        .action("Skip Song", "The station you're listening to, in the car or in your headphones, plays its next song.", [] {
            if (stationIndex() < 0) return util::notify("Turn on the car radio or your headphones first");
            if (!game::nativeOk(kSkip)) return util::notify("This game build doesn't have the native to skip songs");
            vh::invoke<void>(kSkip);
            util::notify("Next song");
        })
        .info("Stations", "How many radio stations the game has unlocked.", [] {
            return game::nativeOk(kStations) ? util::fmt("%d", vh::invoke<int>(kStations)) : std::string("-");
        })
        .action("Choose the Song", "Not possible yet: the game has no known native to pick a station's song (or the station "
                "itself) for a plugin. Skip Song is the working route; this page gets it once the game's radio is mapped.", {})
        .na();
    return id;
}

int buildSpecialVehicles() {
    const int id = ui::create("Special Vehicles", "vicestation_special");
    ui::get(id).rebuild = [](ui::Menu& m) {
        for (const Special& s : kSpecials) {
            const Special sp = s;
            m.action(sp.label, util::fmt(i18n::tr("The gang hideout car, armoured: bulletproof tyres and a strong body. Each "
                     "spawn uses the next of its %d factory looks, so the hideout one comes round.").c_str(),
                     int(vshop::kitsOf(sp.model).empty() ? 0 : vshop::kitsOf(sp.model)[0].presets.size())),
                     [sp] {
                         const std::string setup = setupFor(sp);
                         vehicles::spawnWith(util::modelKey(sp.model), i18n::tr(sp.label), setup, [](const Vehicle& v) { armour(v); });
                     });
        }
        m.action("Armor Vehicle You're In", "Bulletproof tyres, a strong body and strong axles on the car you're in, held "
                 "while it exists: for one picked in Vehicle Spawner > Versions, or any other.", [] {
            const Vehicle v = game::vehicle();
            if (!v.valid()) return util::notify("Get in a vehicle first");
            armour(v);
            util::notify("Vehicle armored");
        });
    };
    return id;
}

void tick(double now) {
    if (now < g_next) return;
    g_next = now + 1.0;
    for (size_t i = 0; i < g_armored.size();) {
        const Vehicle v = g_armored[i];
        if (!game::exists(v)) {
            g_armored.erase(g_armored.begin() + long(i));
            continue;
        }
        VEHICLE::SET_VEHICLE_TYRES_CAN_BURST(v, FALSE);  // a script can turn it back: held, as Indestructible does
        ++i;
    }
}
}  // namespace vsx
