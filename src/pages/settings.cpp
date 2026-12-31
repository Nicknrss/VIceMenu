#include <iterator>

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
        std::vector<std::string> keys, pads;
        for (int vk = VK_F1; vk <= VK_F12; vk++) keys.push_back(menuKeyName(vk));
        page.list(tr("settings.key", "Key that opens the menu"), {}, keys, [&app] { return app.settings.menuKey - VK_F1; }, [&app](int index) { app.setMenuKey(VK_F1 + index); });
        static constexpr const char* kPads[] = {"RB+Down", "RB+Left", "RB+Right", "RB+Up", "LB+RB", "LS+RS", "LB+Down", "LB+Up"};
        for (const char* pad : kPads) pads.emplace_back(pad);
        page.list(tr("settings.pad", "Controller shortcut"), tr("settings.pad.help", "VIceStation uses the same one in every port."), pads,
                  [&app] {
                      for (int i = 0; i < static_cast<int>(std::size(kPads)); i++)
                          if (Shortcut::parse(kPads[i])->buttons == app.settings.shortcut.buttons) return i;
                      return -1;
                  },
                  [&app](int index) { app.setShortcut(*Shortcut::parse(kPads[index])); });
        page.link(tr("diagnostics.title", "Diagnostics"), {}, "diagnostics");
        page.action(tr("settings.reset", "Turn everything off"), tr("settings.reset.help", "Puts every option back to how it came. What you saved stays."), [&app] {
            app.resetOptions();
            app.notices.push(NoticeKind::Done, tr("settings.reset.done", "Everything is back to how it came."));
        });
        std::vector<std::string> names;
        for (const Language& language : languages()) names.push_back(language.name);
        page.list(tr("settings.language", "Language"), tr("settings.language.help", "Changes right away."), names,
                  [&app] { return languageIndex(app.settings.language); }, [&app](int index) { app.setLanguage(index); });
    }});
}

}  // namespace vicemenu
