#include "game/people.h"

#include <iterator>

#include "core/app.h"
#include "game/weapons.h"
#include "i18n/texts.h"
#include "pages/pages.h"

namespace vicemenu {

namespace {

struct Named { const char* key; const char* name; const char* model; };
constexpr Named kAnimals[] = {
    {"animal.alligator", "Alligator", "crr_alligator_american_m_00"}, {"animal.panther", "Panther", "crm_panther_black_m_00"}, {"animal.cougar", "Cougar", "crm_panther_florida_m_00"},
    {"animal.coyote", "Coyote", "crm_coyote_m_00"}, {"animal.boar", "Boar", "crm_boar_wild_m_00"}, {"animal.deer", "Deer", "crm_deer_whitetailed_m_00"}, {"animal.dog", "Dog", "crm_dog_shepherdgerman_m_00"},
    {"animal.rottweiler", "Rottweiler", "crm_dog_rottweiler_m_00"}, {"animal.cat", "Cat", "crm_cat_shorthairamerican_m_00"}, {"animal.chimp", "Chimp", "crm_chimpanzee_western_m_00"},
    {"animal.cow", "Cow", "crm_cattle_holstein_f_00"}, {"animal.pig", "Pig", "crm_pig_yorkshireamerican_m_00"}, {"animal.hen", "Hen", "crb_chicken_leghorn_f_00"}, {"animal.rabbit", "Rabbit", "crm_rabbit_marsh_m_00"},
    {"animal.goose", "Goose", "crb_goose_canada_m_00"}, {"animal.parrot", "Parrot", "crb_parrot_macawscarlet_m_00"}, {"animal.seagull", "Seagull", "crb_gull_laughing_m_00"},
    {"animal.dolphin", "Dolphin", "crm_dolphin_bottlenosecommon_m_00"}, {"animal.shark", "Shark", "crf_shark_tiger_m_00"},
};
constexpr Named kObjects[] = {
    {"object.barrier", "Concrete barrier", "prop_am_barrier_concrete_01b"}, {"object.spikes", "Spike barrier", "prop_am_barrier_spikes_01c"},
    {"object.track", "Race barrier", "prop_am_racing_barrier_03a"}, {"object.bench", "Bench", "prop_am_bench_05a"}, {"object.chair", "Chair", "prop_am_chair_plastic_06a"},
    {"object.sofa", "Sofa", "prop_am_sofa_36a_2s"}, {"object.table", "Picnic table", "prop_am_table_picnic_06b"}, {"object.parasol", "Parasol", "prop_am_parasol_10c"},
    {"object.crate", "Military crate", "prop_am_military_crate_carry_02a_small"}, {"object.flamingo", "Inflatable flamingo", "prop_am_inflatable_flamingo_01a"},
};
struct Scene { const char* key; const char* name; uint32_t scenario; };
constexpr Scene kScenes[] = {
    {"scene.hiphop", "Dance hip hop", 0x2D4B22B4}, {"scene.techno", "Dance techno", 0xFC243571}, {"scene.latin", "Dance Latin", 0x562CB17D},
    {"scene.rock", "Dance rock", 0x34958448}, {"scene.hands", "Dance with your hands up", 0x456735B1}, {"scene.sit", "Sit on the ground", 0x74A70E3A},
    {"scene.smoke_sit", "Sit and smoke", 0x5ECF315D}, {"scene.wall", "Lean on a wall", 0x4226A092}, {"scene.photo", "Take a photo", 0x8DCC66AD},
    {"scene.fish", "Fish", 0x9BD450A8}, {"scene.sweep", "Sweep the floor", 0xD12777CE}, {"scene.beg", "Beg", 0x007211B5},
};

int g_weaponPick = 1;
double g_driveSpeed = 80;
bool g_held;

}  // namespace

void tellPeople(App& app, PeopleResult result, const std::string& done) {
    switch (result) {
        case PeopleResult::Done:
            if (!done.empty()) app.notices.push(NoticeKind::Done, done);
            return;
        case PeopleResult::NoPlayer: return app.notices.push(NoticeKind::Error, tr("game.no_player", "Wait until you are in control of your character."));
        case PeopleResult::Refused: return app.notices.push(NoticeKind::Error, tr("game.refused_any", "The game didn't do it. The reason is in ViceHook.log."));
        case PeopleResult::Full: return app.notices.push(NoticeKind::Info, tr("people.full", "There are too many already. Remove some first."));
        case PeopleResult::Nobody: return app.notices.push(NoticeKind::Info, tr("people.nobody", "There is nothing here for that."));
        case PeopleResult::NoVehicle: return app.notices.push(NoticeKind::Info, tr("people.no_vehicle", "Get into a vehicle first."));
        case PeopleResult::NoWaypoint: return app.notices.push(NoticeKind::Info, tr("teleport.no_waypoint", "Mark a place on the map first."));
    }
}

namespace {

template <class Work>
void start(App& app, Work work, std::string done = {}) {
    app.jobs.start([&app, work, done] { tellPeople(app, work(), done); });
}

uint32_t weaponPicked() {
    constexpr const char* kPicks[] = {nullptr, "weaponspec_pistol_service_default"};
    if (g_weaponPick < 2) return kPicks[g_weaponPick] ? joaat(kPicks[g_weaponPick]) : 0;
    for (const WeaponModel& weapon : weaponModels())
        if (weapon.group == (g_weaponPick == 2 ? WeaponGroup::Rifles : WeaponGroup::Shotguns)) return weaponKey(weapon);
    return 0;
}

void weaponRow(Page& page) {
    page.list(tr("people.weapon", "Their weapon"), {}, {tr("workshop.none", "None"), tr("people.pistol", "Pistol"), tr("people.rifle", "Rifle"), tr("people.shotgun", "Shotgun")},
              [] { return g_weaponPick; }, [](int index) { g_weaponPick = index; });
}

void orderRow(App& app, Page& page, std::string label, std::string help, Order order) {
    page.action(std::move(label), std::move(help), [&app, order] { start(app, [&app, order] { return app.people.order(order); }); });
}

}  // namespace

void definePeoplePages(App& app) {
    app.menu.define("people", {[] { return tr("people.title", "People and animals"); }, [&app](Page& page) {
        page.header(tr("people.guards", "Bodyguards"));
        weaponRow(page);
        page.action(tr("people.guard", "Call a bodyguard"), tr("people.guard.help", "Follows you and defends you. Up to 7."), [&app] {
            start(app, [&app] { return app.people.create(modelKey("s_m_x_aa_privatesecurityhighend_00"), true, weaponPicked()); });
        });
        page.action(tr("people.recruit", "Recruit whoever is closest"), {}, [&app] { start(app, [&app] { return app.people.recruitNearest(); }); });
        orderRow(app, page, tr("people.follow", "Follow me"), {}, Order::Follow);
        orderRow(app, page, tr("people.stay", "Stay here"), {}, Order::Stay);
        orderRow(app, page, tr("people.attack", "Attack who I'm aiming at"), tr("people.attack.help", "Aim at someone before you open the menu."), Order::Attack);
        page.action(tr("people.dismiss", "Dismiss the bodyguards"), {}, [&app] { start(app, [&app] { return app.people.remove(true); }); });
        page.link(tr("inspector.title", "Inspector"), tr("inspector.help", "Pick one person and choose what happens to them."), "inspector");
        page.link(tr("cast.title", "Saved people"), {}, "cast");
        page.header(tr("people.others", "Everyone else"));
        page.action(tr("characters.random", "Random passer-by"), {}, [&app] {
            const auto models = streetPeople();
            const char* model = models[GetTickCount64() % models.size()];
            start(app, [&app, model] { return app.people.create(modelKey(model), false, 0); });
        });
        page.link(tr("people.known", "Someone from the story"), {}, "people.known");
        page.link(tr("people.animals", "Animals"), {}, "people.animals");
        const std::string all = tr("people.order.help", "For every person and animal you created here.");
        orderRow(app, page, tr("people.wander", "Walk around"), all, Order::Wander);
        orderRow(app, page, tr("people.hands_up", "Hands up"), all, Order::HandsUp);
        orderRow(app, page, tr("people.flee", "Run away from me"), all, Order::Flee);
        orderRow(app, page, tr("people.fight", "Fight each other"), all, Order::Fight);
        page.action(tr("people.remove", "Remove them all"), all, [&app] { start(app, [&app] { return app.people.remove(false); }); });
    }});
    app.menu.define("people.known", {[] { return tr("people.known", "Someone from the story"); }, [&app](Page& page) {
        weaponRow(page);
        for (const PersonModel& who : knownPeople())
            page.action(who.name, {}, [&app, who] { start(app, [&app, who] { return app.people.create(modelKey(who.model), false, weaponPicked()); }); });
    }});
    app.menu.define("people.animals", {[] { return tr("people.animals", "Animals"); }, [&app](Page& page) {
        page.link(tr("beasts.title", "Every animal"), {}, "beasts");
        for (const Named& animal : kAnimals)
            page.action(tr(animal.key, animal.name), {}, [&app, animal] { start(app, [&app, animal] { return app.people.create(modelKey(animal.model), false, 0); }); });
    }});
    app.menu.define("objects", {[] { return tr("objects.title", "Objects"); }, [&app](Page& page) {
        page.link(tr("scenery.title", "Saved builds"), {}, "scenery");
        page.link(tr("props.title", "Every object"), {}, "props");
        page.header(tr("objects.last", "The last one placed"));
        const auto move = [&](std::string label, float forward, float up, float turn) {
            page.action(std::move(label), {}, [&app, forward, up, turn] { start(app, [&app, forward, up, turn] { return app.people.moveObject(forward, up, turn); }); });
        };
        move(tr("objects.forward", "Push away"), 0.25f, 0, 0);
        move(tr("objects.closer", "Pull closer"), -0.25f, 0, 0);
        move(tr("objects.up", "Raise"), 0, 0.25f, 0);
        move(tr("objects.down", "Lower"), 0, -0.25f, 0);
        move(tr("objects.turn", "Turn"), 0, 0, 0.26f);
        page.toggle(tr("objects.hold", "Attach to me"), {}, [] { return g_held; }, [&app](bool on) {
            g_held = on;
            start(app, [&app, on] { return app.people.holdObject(on); });
        });
        page.action(tr("objects.remove", "Remove the last one"), {}, [&app] { start(app, [&app] { return app.people.removeObject(false); }); });
        page.action(tr("people.remove", "Remove them all"), {}, [&app] { start(app, [&app] { return app.people.removeObject(true); }); });
        page.header(tr("objects.place", "Place in front of you"));
        for (const Named& object : kObjects)
            page.action(tr(object.key, object.name), {}, [&app, object] { start(app, [&app, object] { return app.people.placeObject(modelKey(object.model)); }); });
    }});
    app.menu.define("scenes", {[] { return tr("scenes.title", "Animations"); }, [&app](Page& page) {
        page.link(tr("clips.title", "Every animation"), {}, "clips");
        page.action(tr("scenes.stop", "Stop"), {}, [&app] { start(app, [] { return playScenario(0); }); });
        for (const Scene& scene : kScenes)
            page.action(tr(scene.key, scene.name), {}, [&app, scene] { start(app, [scene] { return playScenario(scene.scenario); }); });
    }});
    app.menu.define("clothes", {[] { return tr("clothes.title", "Clothes"); }, [&app](Page& page) {
        page.link(tr("looks.title", "Saved looks"), {}, "looks");
        page.link(tr("worn.title", "What I'm wearing"), {}, "worn");
        page.link(tr("wardrobe.title", "Clothes for the wardrobe"), {}, "wardrobe");
        page.action(tr("clothes.save", "Keep what I'm wearing"), tr("clothes.save.help", "Until the game closes."),
                    [&app] { start(app, saveOutfit, tr("clothes.saved", "Outfit kept.")); });
        page.action(tr("clothes.wear", "Wear what I kept"), {}, [&app] { start(app, [] { return wearOutfit(false); }); });
        page.action(tr("clothes.copy", "Copy whoever is closest"), {}, [&app] { start(app, [] { return wearOutfit(true); }); });
    }});
    app.menu.define("autopilot", {[] { return tr("autopilot.title", "Autopilot"); }, [&app](Page& page) {
        page.number(tr("autopilot.speed", "Speed"), {}, 20, 200, 10, [] { return g_driveSpeed; }, [](double value) { g_driveSpeed = value; },
                    [](double value) { return std::to_string(static_cast<int>(value)) + " km/h"; });
        page.action(tr("autopilot.waypoint", "Drive to the marked place"), {}, [&app] { start(app, [] { return driveToWaypoint(static_cast<float>(g_driveSpeed / 3.6)); }); });
        page.action(tr("autopilot.around", "Drive around"), {}, [&app] { start(app, [] { return driveAround(static_cast<float>(g_driveSpeed / 3.6)); }); });
        page.action(tr("autopilot.stop", "Take the wheel back"), {}, [&app] { start(app, stopDriving); });
    }});
}

}  // namespace vicemenu
