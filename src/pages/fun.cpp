#include "core/app.h"
#include "i18n/texts.h"
#include "pages/pages.h"

namespace vicemenu {

void defineFunPages(App& app) {
    app.menu.define("camera", {[] { return tr("camera.title", "Camera and flight"); }, [&app](Page& page) {
        Cheats& now = app.settings.cheats;
        page.list(tr("camera.mode", "Mode"), tr("camera.mode.help", "To fly or move the free camera: W A S D, Space, Ctrl and Shift, or the sticks and triggers, with the menu closed."),
                  {tr("camera.normal", "Normal"), tr("camera.first", "First person"), tr("camera.fly", "Fly through walls"), tr("camera.free", "Free camera"), tr("camera.cinema", "Movie camera")},
                  [&now] { return now.cameraMode; }, [&now](int index) { now.cameraMode = index; });
        page.toggle(tr("camera.night", "Night vision"), {}, [&now] { return now.nightVision; }, [&now](bool on) { now.nightVision = on; });
        page.toggle(tr("camera.heat", "Heat vision"), {}, [&now] { return now.heatVision; }, [&now](bool on) { now.heatVision = on; });
    }});
    app.menu.define("effects", {[] { return tr("effects.title", "Effects"); }, [&app](Page& page) {
        Cheats& now = app.settings.cheats;
        page.list(tr("effects.disaster", "Disaster"), tr("effects.disaster.help", "Lasts until you pick None. Save the game first."),
                  {tr("workshop.none", "None"), tr("effects.meteors", "Meteor shower"), tr("effects.tornado", "Tornado"), tr("effects.quake", "Earthquake"),
                   tr("effects.hole", "Black hole"), tr("effects.zombies", "Zombies"), tr("effects.cars", "Raining cars"), tr("effects.riot", "Riot"), tr("effects.panic", "Everyone runs"), tr("effects.people", "Raining people")},
                  [&now] { return now.disaster; }, [&now](int index) { now.disaster = index; });
        page.number(tr("effects.wind", "Wind"), {}, -1, 12, 1, [&now] { return now.wind; }, [&now](double value) { now.wind = value; },
                    [](double value) { return value < 0 ? tr("camera.normal", "Normal") : std::to_string(static_cast<int>(value)); });
        page.number(tr("effects.gravity", "Gravity"), {}, 1.8, 9.8, 1, [&now] { return now.gravity; }, [&now](double value) { now.gravity = value; },
                    [](double value) { return percent(value / 9.8); });
    }});
    app.menu.define("screen", {[] { return tr("screen.title", "On screen"); }, [&app](Page& page) {
        cheat(app, page, tr("screen.speed", "Speedometer"), {}, &Cheats::speedometer);
        cheat(app, page, tr("screen.crosshair", "Crosshair"), {}, &Cheats::crosshair);
        cheat(app, page, tr("screen.info", "Info panel"), tr("screen.info.help", "Frames per second, position and time."), &Cheats::infoPanel);
        cheat(app, page, tr("screen.radar", "Radar"), tr("screen.radar.help", "People and vehicles up to 100 metres around you."), &Cheats::radar);
        cheat(app, page, tr("screen.clean", "Clean recording"), tr("screen.clean.help", "With the menu closed, nothing of ours shows on the screen."), &Cheats::cleanScreen);
        cheat(app, page, tr("screen.people", "Mark people"), tr("screen.marks.help", "Up to 120 metres away, with the distance."), &Cheats::markPeople);
        cheat(app, page, tr("screen.vehicles", "Mark vehicles"), tr("screen.marks.help", "Up to 120 metres away, with the distance."), &Cheats::markVehicles);
    }});
}

}  // namespace vicemenu
