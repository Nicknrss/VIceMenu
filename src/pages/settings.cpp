#include "core/app.h"
#include "i18n/texts.h"
#include "pages/pages.h"

namespace vicemenu {

void defineSettingsPage(App& app) {
    app.menu.define("settings", {[] { return tr("settings.title", "Settings"); }, [&app](Page& page) {
        page.number(tr("settings.size", "Size"), tr("settings.size.help", "Make it bigger if you play far from the screen."),
                    Settings::kMinSize, Settings::kMaxSize, 5, [&app] { return app.settings.size; },
                    [&app](double value) {
                        app.settings.size = static_cast<int>(value);
                        app.save("vm.size", std::to_string(app.settings.size));
                        app.refreshLook();
                    },
                    [](double value) { return std::to_string(static_cast<int>(value)) + "%"; });
        page.list(tr("settings.side", "Position"), tr("settings.side.help", "Side of the screen where the menu opens."),
                  {tr("settings.side.left", "Left"), tr("settings.side.right", "Right")},
                  [&app] { return app.settings.rightSide ? 1 : 0; },
                  [&app](int index) {
                      app.settings.rightSide = index == 1;
                      app.save("vm.side", index == 1 ? "right" : "left");
                      app.refreshLook();
                  });
        page.list(tr("settings.theme", "Theme"), tr("settings.theme.help", "High contrast is easier to read on a TV or in the sun."),
                  {tr("settings.theme.sunset", "Sunset"), tr("settings.theme.contrast", "High contrast")},
                  [&app] { return themeIndex(app.settings.theme); }, [&app](int index) { app.setTheme(index); });
        page.toggle(tr("settings.motion", "Animations"), tr("settings.motion.help", "Turn off to make the menu move without transitions."),
                    [&app] { return app.settings.animations; },
                    [&app](bool on) {
                        app.settings.animations = on;
                        app.save("vm.animations", on ? "1" : "0");
                        app.refreshLook();
                    });
        std::vector<std::string> names;
        for (const Language& language : languages()) names.push_back(language.name);
        page.list(tr("settings.language", "Language"), tr("settings.language.help", "Changes right away."), names,
                  [&app] { return languageIndex(app.settings.language); }, [&app](int index) { app.setLanguage(index); });
    }});
}

}  // namespace vicemenu
