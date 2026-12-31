#include <algorithm>
#include <string>

#include "core/app.h"
#include "i18n/texts.h"
#include "pages/pages.h"

namespace vicemenu {

namespace {

}  // namespace

void tellTeleport(App& app, TeleportResult result) {
    switch (result) {
        case TeleportResult::Done: return;
        case TeleportResult::NoPlayer: return app.notices.push(NoticeKind::Error, tr("game.no_player", "Wait until you are in control of your character."));
        case TeleportResult::NoWaypoint: return app.notices.push(NoticeKind::Info, tr("teleport.no_waypoint", "Mark a place on the map first."));
        case TeleportResult::NoGround: return app.notices.push(NoticeKind::Error, tr("teleport.no_ground", "There was no ground there. You are back where you were."));
        case TeleportResult::NoReturn: return app.notices.push(NoticeKind::Info, tr("teleport.no_return", "You haven't teleported yet."));
    }
}

namespace {

// Coordenadas das áreas do gta6-hash-database (MIT); os nomes foram escritos por nós.
struct Known { const char* name; float x, y; };
constexpr Known kKnown[] = {
    {"Abismo Key", -4296, -7458}, {"Ambrosia", -2852, 3901}, {"Ambrosia Raceway", -2945, 4722}, {"Belville", -1155, 3376}, {"Bobcat Key", -6383, -1895},
    {"Boone Speedway", -3118, -3378}, {"Buckskin Swamp", -3834, 1203}, {"Casino", -3976, 761}, {"Catalan Key", -235, -2118}, {"Corsair Key", -844, -3911},
    {"Dalton Island", 1849, -1366}, {"Downtown Vice City", -515, -47}, {"Frampton Islands", -1542, 8324}, {"Galaxy Mall", -491, 4783}, {"Gloriana Key", 756, -1647},
    {"Goose Key", -7050, 4645}, {"Grassrivers", -4358, -3317}, {"Hamlet", -2743, -3297}, {"Kalaga", -3572, 6615}, {"Kelly County", -5766, 3189}, {"Key Lento", -2609, -6326},
    {"Leonida State Prison", -5126, 1676}, {"Little Cuba", -1197, 94}, {"Millport", -1197, 6615}, {"Ocean Beach", 1780, 313}, {"Port Gellhorn", -6501, 3968},
    {"Port VC", 723, -525}, {"Rimini Mall", -6916, 40}, {"Starfish Island", 773, 512}, {"Stockyard", -350, 1872}, {"Sun International Mall", -622, -97},
    {"Vice Beach", 1354, 889}, {"Vice City International Airport", -2482, -703}, {"Washington Beach", 1463, 2190}, {"Zephyr Islands", -6995, 6180},
};

std::string placeName(const Place& place) { return fillIn(tr("teleport.place", "Place {0}"), std::to_string(place.number)); }

void savePlaces(App& app) {
    if (!app.savePlaces()) app.notices.push(NoticeKind::Error, tr("notice.save", "Your settings couldn't be saved. They hold until the game closes."));
    app.menu.refresh();
}

}  // namespace

void defineTeleportPages(App& app) {
    app.menu.define("teleport", {[] { return tr("teleport.title", "Teleport"); }, [&app](Page& page) {
        page.action(tr("teleport.waypoint", "To the marked place"), tr("teleport.waypoint.help", "Goes to the place you marked on the map. Your vehicle comes along."),
                    [&app] { app.jobs.start([&app] { tellTeleport(app, app.teleport.toWaypoint()); }); });
        page.number(tr("teleport.above", "Arrive higher up"),
                    tr("teleport.above.help", "Metres above the roof, road or water at the marked place or a listed one. You fall from there: 0 lands you standing."),
                    0, Settings::kMaxAbove, 1, [&app] { return app.settings.teleportAbove; },
                    [&app](double value) {
                        app.settings.teleportAbove = static_cast<int>(value);
                        app.save("vm.teleport_above", std::to_string(app.settings.teleportAbove));
                    },
                    [](double value) { return std::to_string(static_cast<int>(value)) + " m"; });
        page.action(tr("teleport.back", "Back to where I was"), {}, [&app] { app.jobs.start([&app] { tellTeleport(app, app.teleport.back()); }); });
        page.action(tr("teleport.forward", "10 metres ahead"), tr("teleport.forward.help", "Good for getting past a door or a fence."),
                    [&app] { app.jobs.start([&app] { tellTeleport(app, app.teleport.forward(10)); }); });
        page.link(tr("teleport.known", "Places in Leonida"), {}, "teleport.known");
        page.link(tr("map.title", "Cities and gas stations"), {}, "map");
        page.link(tr("codex.title", "VIce Codex guide"), {}, "codex");
        page.link(tr("moments.title", "My moments"), {}, "moments");
        page.header(tr("teleport.saved", "My places"));
        page.action(tr("teleport.save", "Save this place"), {}, [&app] {
            auto here = app.teleport.here();
            if (!here) return tellTeleport(app, TeleportResult::NoPlayer);
            here->number = nextPlaceNumber(app.places);
            app.places.push_back(*here);
            app.notices.push(NoticeKind::Done, fillIn(tr("teleport.saved.done", "{0} saved."), placeName(*here)));
            savePlaces(app);
        });
        for (const Place& place : app.places)
            page.action(placeName(place), {}, [&app, place] { app.jobs.start([&app, place] { tellTeleport(app, app.teleport.to(place)); }); });
        if (!app.places.empty()) page.link(tr("teleport.forget", "Delete a place"), {}, "teleport.forget");
    }});
    app.menu.define("teleport.known", {[] { return tr("teleport.known", "Places in Leonida"); }, [&app](Page& page) {
        for (const Known& place : kKnown)
            page.action(place.name, {}, [&app, place] { app.jobs.start([&app, place] { tellTeleport(app, app.teleport.toSpot(place.x, place.y)); }); });
    }});
    app.menu.define("teleport.forget", {[] { return tr("teleport.forget", "Delete a place"); }, [&app](Page& page) {
        for (const Place& place : app.places)
            page.action(placeName(place), tr("teleport.forget.help", "Deletes it right away."), [&app, number = place.number] {
                app.places.erase(std::remove_if(app.places.begin(), app.places.end(), [number](const Place& p) { return p.number == number; }), app.places.end());
                savePlaces(app);
            });
    }});
}

}  // namespace vicemenu
