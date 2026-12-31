#include "core/app.h"
#include "i18n/texts.h"
#include "pages/pages.h"

namespace vicemenu {

void definePages(App& app) {
    defineMainPage(app);
    definePlayerPages(app);
    defineWeaponsPages(app);
    defineCharactersPage(app);
    defineTeleportPages(app);
    defineWorldPage(app);
    defineVehiclesPage(app);
    defineSettingsPage(app);
    defineAboutPage(app);
    defineWorkshopPages(app);
    definePeoplePages(app);
    defineFunPages(app);
    defineFinderPages(app);
    defineExtraPages(app);
}

void defineMainPage(App& app) {
    app.menu.define("main", {[] { return tr("main.title", "Main menu"); }, [](Page& page) {
        page.link(tr("player.title", "Player"), tr("main.player.help", "Invincible, health, stamina, speed and jump."), "player", Picture::Player);
        page.link(tr("wanted.title", "Wanted level"), tr("main.wanted.help", "Lose the police, choose the stars or lock them."), "wanted", Picture::Wanted);
        page.link(tr("money.title", "Money"), tr("main.money.help", "Wallet, stash and bank."), "money", Picture::Money);
        page.link(tr("profile.title", "Honor"), tr("main.profile.help", "Jason's and Lucia's criminal profile, one by one."), "profile", Picture::Profile);
        page.link(tr("weapons.title", "Weapons"), tr("main.weapons.help", "Every weapon, and endless ammo."), "weapons", Picture::Weapon);
        page.link(tr("vehicles.title", "Vehicles"), tr("main.vehicles.help", "Cars, motorcycles, boats and aircraft, by type."), "vehicles", Picture::Vehicle);
        page.link(tr("characters.title", "Characters"), tr("main.characters.help", "Swap Jason or Lucia for someone else."), "characters", Picture::Player);
        page.link(tr("teleport.title", "Teleport"), tr("main.teleport.help", "The marked place and the ones you save."), "teleport", Picture::Teleport);
        page.link(tr("world.title", "World"), tr("main.world.help", "Time, weather, traffic, game speed and music."), "world", Picture::World);
        page.link(tr("people.title", "People and animals"), tr("main.people.help", "Bodyguards, passers-by and animals."), "people", Picture::Player);
        page.link(tr("objects.title", "Objects"), tr("main.objects.help", "Place things in the world, move them and remove them."), "objects", Picture::World);
        page.link(tr("camera.title", "Camera and flight"), tr("main.camera.help", "First person, free camera, movie camera and flying."), "camera", Picture::World);
        page.link(tr("effects.title", "Effects"), tr("main.effects.help", "Meteors, tornado, zombies and gravity."), "effects", Picture::World);
        page.link(tr("screen.title", "On screen"), tr("main.screen.help", "Speedometer, crosshair, info panel and markers."), "screen", Picture::World);
        page.link(tr("codex.title", "VIce Codex guide"), tr("main.codex.help", "Collectibles, safes and 7,800 places."), "codex", Picture::Teleport);
        page.link(tr("remote.title", "Phone control"), tr("main.remote.help", "Use this menu from your phone."), "remote");
        page.link(tr("search.title", "Search"), tr("main.search.help", "Finds anything in the menu by name."), "search");
        page.link(tr("favorites.title", "Favorites"), tr("main.favorites.help", "The items you marked."), "favorites");
        page.link(tr("recent.title", "Used recently"), tr("main.recent.help", "The last things you used."), "recent");
        page.link(tr("settings.title", "Settings"), tr("main.settings.help", "Size, position, theme and language of the menu."), "settings", Picture::Settings);
        page.link(tr("about.title", "About"), tr("main.about.help", "Version, credits and licences."), "about", Picture::About);
    }});
}

}  // namespace vicemenu
