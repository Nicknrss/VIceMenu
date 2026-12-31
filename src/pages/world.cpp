#include <cstdio>
#include <iterator>
#include <string>

#include "core/app.h"
#include "i18n/texts.h"
#include "pages/pages.h"

namespace vicemenu {

namespace {
constexpr const char* kWeather[] = {nullptr, "sunny", "fog", "am_heavyrain", "am_thunder_storm", "hurricane",
                                       "am_clear", "am_scattered_clouds", "am_overcast", "am_haze", "am_drizzle", "am_veryfoggy", "am_tropical_storm", "sandstorm"};
constexpr double kSpeeds[] = {1, 0.75, 0.5, 0.25};
}  // namespace

std::string times(double value) {
    char text[16];
    snprintf(text, sizeof(text), value == static_cast<int>(value) ? "%.0fx" : "%.2fx", value);
    return text;
}

void pickWeather(App& app, int index) {
    if (index < 0 || index >= static_cast<int>(std::size(kWeather))) return;
    app.weatherPick = index;
    setWeather(kWeather[index]);
}

void defineWorldPage(App& app) {
    app.menu.define("world", {[] { return tr("world.title", "World"); }, [&app](Page& page) {
        Cheats& now = app.settings.cheats;
        page.number(tr("world.hour", "Time"), {}, 0, 23, 1, [] { return clockHour(); }, [](double hour) { setClockHour(static_cast<int>(hour)); },
                    [](double hour) {
                        char text[8];
                        snprintf(text, sizeof(text), "%02d:00", static_cast<int>(hour));
                        return std::string(text);
                    });
        page.toggle(tr("world.stop_clock", "Stop the clock"), {}, [&now] { return now.clockStopped; }, [&now](bool on) { now.clockStopped = on; });
        page.list(tr("world.weather", "Weather"), tr("world.weather.help", "Stays until you pick another. Back to normal, the game takes about a minute to choose."),
                  {tr("world.weather.normal", "Normal"), tr("world.weather.sunny", "Sunny"), tr("world.weather.fog", "Fog"), tr("world.weather.rain", "Heavy rain"),
                   tr("world.weather.storm", "Thunderstorm"), tr("world.weather.hurricane", "Hurricane"),
                   tr("world.weather.clear", "Clear"), tr("world.weather.clouds", "Scattered clouds"), tr("world.weather.overcast", "Overcast"),
                   tr("world.weather.haze", "Haze"), tr("world.weather.drizzle", "Drizzle"), tr("world.weather.thick_fog", "Thick fog"),
                   tr("world.weather.tropical", "Tropical storm"), tr("world.weather.sand", "Sandstorm")},
                  [&app] { return app.weatherPick; },
                  [&app](int index) { pickWeather(app, index); });
        page.list(tr("world.speed", "Game speed"), tr("world.speed.help", "Below 100% is slow motion."), {"100%", "75%", "50%", "25%"},
                  [&now] {
                      for (int i = 0; i < static_cast<int>(std::size(kSpeeds)); i++)
                          if (kSpeeds[i] == now.gameSpeed) return i;
                      return 0;
                  },
                  [&now](int index) { now.gameSpeed = kSpeeds[index]; });
        page.number(tr("world.traffic", "Traffic"), {}, 0, 2, 0.25, [&now] { return now.traffic; }, [&now](double value) { now.traffic = value; }, percent);
        page.number(tr("world.people", "People on the street"), {}, 0, 2, 0.25, [&now] { return now.people; }, [&now](double value) { now.people = value; }, percent);
        page.header(tr("world.music", "Music"));
        page.link(tr("radio.title", "Radio"), {}, "radio");
        page.action(tr("world.skip", "Skip the song"), tr("world.skip.help", "Works with the radio on."), [] { skipSong(); });
    }});
}

std::string percent(double value) { return std::to_string(static_cast<int>(value * 100 + 0.5)) + "%"; }

}  // namespace vicemenu
