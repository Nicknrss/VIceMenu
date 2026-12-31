#include <string>

#include "core/app.h"
#include "core/hook_extras.h"
#include "game/arsenal.h"
#include "game/weapons.h"
#include "i18n/texts.h"
#include "natives.h"
#include "pages/pages.h"

namespace vicemenu {

namespace {

constexpr int kGroups = static_cast<int>(WeaponGroup::Count);

std::string groupName(int group) {
    switch (static_cast<WeaponGroup>(group)) {
        case WeaponGroup::Pistols: return tr("weapons.pistols", "Pistols");
        case WeaponGroup::Revolvers: return tr("weapons.revolvers", "Revolvers");
        case WeaponGroup::Smgs: return tr("weapons.smgs", "Submachine guns");
        case WeaponGroup::Shotguns: return tr("weapons.shotguns", "Shotguns");
        case WeaponGroup::Rifles: return tr("weapons.rifles", "Rifles");
        case WeaponGroup::Snipers: return tr("weapons.snipers", "Sniper rifles");
        case WeaponGroup::Heavy: return tr("weapons.heavy", "Heavy weapons");
        case WeaponGroup::Thrown: return tr("weapons.thrown", "Thrown");
        case WeaponGroup::Melee: return tr("weapons.melee", "Melee");
        case WeaponGroup::Tools: return tr("weapons.tools", "Tools");
        default: return {};
    }
}

// group: -1 é tudo, menos as ferramentas
void giveMany(App& app, int group) {
    app.jobs.start([&app, group] {
        const auto give = hookExtras().giveWeapon;
        if (!give) return tellOldHook(app);
        int given = 0;
        for (const WeaponModel& weapon : weaponModels()) {
            const int its = static_cast<int>(weapon.group);
            if (group < 0 ? weapon.group != WeaponGroup::Tools : its == group) given += give(PLAYER::PLAYER_PED_ID(), weaponKey(weapon)) != FALSE;
        }
        app.notices.push(given ? NoticeKind::Done : NoticeKind::Error, fillIn(tr("weapons.given", "Weapons received: {0}."), std::to_string(given)));
    });
}

void giveOne(App& app, const WeaponModel& weapon) {
    app.jobs.start([&app, weapon] {
        const auto give = hookExtras().giveWeapon;
        if (!give) return tellOldHook(app);
        if (give(PLAYER::PLAYER_PED_ID(), weaponKey(weapon))) app.notices.push(NoticeKind::Done, fillIn(tr("vehicles.done", "{0} delivered."), weapon.name));
        else app.notices.push(NoticeKind::Error, tr("weapons.refused", "The game didn't give you this weapon."));
    });
}

}  // namespace

void defineWeaponsPages(App& app) {
    app.menu.define("weapons", {[] { return tr("weapons.title", "Weapons"); }, [&app](Page& page) {
        page.action(tr("weapons.all", "Give every weapon"), {}, [&app] { giveMany(app, -1); });
        cheat(app, page, tr("weapons.infinite", "Endless ammo, no reloading"), {}, &Cheats::infiniteAmmo);
        cheat(app, page, tr("weapons.aim", "Perfect aim"), tr("weapons.aim.help", "Bullets don't spread. It is for everyone with the same weapon."), &Cheats::perfectAim);
        page.action(tr("weapons.refill", "Fill up the weapon in hand"), {}, [] { WEAPON::_REFILL_AMMO_IN_CURRENT_PED_WEAPON(PLAYER::PLAYER_PED_ID()); });
        page.list(tr("weapons.mode", "Weapon mode"), tr("weapons.mode.help", "What your shots do. Telekinesis: aim to lift, shoot to throw."),
                  {tr("camera.normal", "Normal"), tr("weapons.mode.explosive", "Explosive"), tr("weapons.mode.push", "Push"), tr("weapons.mode.lift", "Telekinesis"),
                   tr("weapons.mode.freeze", "Freeze"), tr("weapons.mode.fire", "Fire"), tr("weapons.mode.erase", "Erase"), tr("weapons.mode.teleport", "Teleport there"),
                   tr("weapons.mode.vehicle", "Shoot cars"), tr("weapons.mode.money", "Money")},
                  [&app] { return app.settings.cheats.gunMode; }, [&app](int index) { app.settings.cheats.gunMode = index; });
        page.link(tr("loadouts.title", "Weapon sets"), {}, "loadouts");
        page.action(tr("weapons.drop", "Remove the weapon in hand"), {}, [&app] {
            app.jobs.start([&app] {
                if (!dropWeaponInHand()) app.notices.push(NoticeKind::Error, tr("weapons.not_dropped", "The game didn't remove it. Hold the weapon first."));
            });
        });
        page.action(tr("weapons.drop_all", "Remove every weapon"), {}, [&app] {
            app.jobs.start([&app] { app.notices.push(NoticeKind::Done, fillIn(tr("weapons.dropped", "Weapons removed: {0}."), std::to_string(dropAllWeapons()))); });
        });
        page.header(tr("weapons.choose", "Choose a weapon"));
        for (int group = 0; group < kGroups; group++) page.link(groupName(group), {}, "weapons." + std::to_string(group));
    }});
    const auto setName = [](const SavedSet& set) { return fillIn(tr("loadouts.set", "Set {0}"), std::to_string(set.number)); };
    app.menu.define("loadouts", {[] { return tr("loadouts.title", "Weapon sets"); }, [&app, setName](Page& page) {
        page.action(tr("loadouts.save", "Save the weapons I have"), {}, [&app, setName] {
            app.jobs.start([&app, setName] {
                SavedSet set{nextSetNumber(app.loadouts), 0, weaponsCarried()};
                if (set.ids.empty()) return app.notices.push(NoticeKind::Info, tr("loadouts.empty", "You have no weapons to save."));
                app.notices.push(NoticeKind::Done, fillIn(tr("teleport.saved.done", "{0} saved."), setName(set)));
                app.loadouts.push_back(std::move(set));
                app.saveSets();
                app.menu.refresh();
            });
        });
        for (const SavedSet& set : app.loadouts)
            page.action(setName(set), fillIn(tr("loadouts.count", "Weapons: {0}."), std::to_string(set.ids.size())), [&app, set] {
                app.jobs.start([&app, set] {
                    const int given = giveWeapons(set.ids);
                    if (given < 0) return tellOldHook(app);
                    app.notices.push(NoticeKind::Done, fillIn(tr("weapons.given", "Weapons received: {0}."), std::to_string(given)));
                });
            });
        if (!app.loadouts.empty())
            page.action(tr("loadouts.forget", "Delete the last set"), {}, [&app] {
                app.loadouts.pop_back();
                app.saveSets();
                app.menu.refresh();
            });
    }});
    for (int group = 0; group < kGroups; group++) {
        app.menu.define("weapons." + std::to_string(group), {[group] { return groupName(group); }, [&app, group](Page& page) {
            page.action(tr("weapons.all_of_these", "Give all of these"), {}, [&app, group] { giveMany(app, group); });
            for (const WeaponModel& weapon : weaponModels())
                if (static_cast<int>(weapon.group) == group) page.action(weapon.name, {}, [&app, weapon] { giveOne(app, weapon); });
        }});
    }
}

}  // namespace vicemenu
