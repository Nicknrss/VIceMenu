#include "core/app.h"
#include "i18n/texts.h"
#include "pages/pages.h"

namespace vicemenu {

void definePages(App& app) {
    defineMainPage(app);
    defineCharactersPage(app);
    defineVehiclesPage(app);
    defineSettingsPage(app);
    defineAboutPage(app);
}

void defineMainPage(App& app) {
    app.menu.define("main", {[] { return tr("main.title", "Main menu"); }, [](Page& page) {
        page.link(tr("characters.title", "Characters"), tr("main.characters.help", "Swap Jason or Lucia for someone else."), "characters", Picture::Player);
        page.link(tr("vehicles.title", "Vehicles"), tr("main.vehicles.help", "Cars, motorcycles, boats and aircraft, by type."), "vehicles", Picture::Vehicle);
        page.link(tr("settings.title", "Settings"), tr("main.settings.help", "Size, position, theme and language of the menu."), "settings", Picture::Settings);
        page.link(tr("about.title", "About"), tr("main.about.help", "Version, credits and licences."), "about", Picture::About);
    }});
}

}  // namespace vicemenu
