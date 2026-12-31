// Catálogos grandes, visual, inspetor, cenas guardadas, guia do VIce Codex, celular e diagnóstico.
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>
#include <set>

#include "core/app.h"
#include "core/hook_extras.h"
#include "core/version.h"
#include "game/catalogs.h"
#include "game/looks.h"
#include "game/weapons.h"
#include "game/workshop.h"
#include "i18n/texts.h"
#include "natives.h"
#include "pages/pages.h"

namespace vicemenu {

namespace {

struct GroupName { const char* key; const char* name; };
constexpr GroupName kGroupNames[] = {
    {"group.shoes", "Shoes"}, {"group.hats", "Hats"}, {"group.glasses", "Glasses"}, {"group.nails", "Nails"}, {"group.tops", "T-shirts and tops"},
    {"group.shirts", "Shirts"}, {"group.sweatshirts", "Sweatshirts and hoodies"}, {"group.jackets", "Jackets and vests"}, {"group.pants", "Pants"},
    {"group.shorts", "Shorts"}, {"group.skirts", "Skirts"}, {"group.dresses", "Dresses and jumpsuits"}, {"group.underwear", "Underwear and swimwear"},
    {"group.masks", "Masks"}, {"group.gloves", "Gloves"}, {"group.bags", "Bags"}, {"group.jewelry", "Jewelry and watches"}, {"group.other", "Other"},
    {"group.furniture", "Furniture"}, {"group.fences", "Barriers and fences"}, {"group.boxes", "Boxes and containers"}, {"group.lights", "Lights"},
    {"group.street", "Street and signs"}, {"group.machines", "Machines and sound"}, {"group.wrecks", "Vehicles and wrecks"}, {"group.leisure", "Leisure"},
    {"group.buildings", "Buildings"}, {"group.dances", "Dances"}, {"group.gestures", "Gestures"}, {"group.faces", "Faces"}, {"group.club", "Club"},
    {"group.sports", "Sports"}, {"group.towns", "Cities and towns"}, {"group.neighborhoods", "Neighborhoods"}, {"group.gas", "Gas stations"},
    {"group.properties", "Properties"}, {"group.mammals", "Mammals"}, {"group.birds", "Birds"}, {"group.fish", "Fish"}, {"group.reptiles", "Reptiles"},
    {"group.frogs", "Frogs and toads"}, {"group.crabs", "Crabs"},
};
// Na ordem das categorias de tools/make_codex.py
constexpr GroupName kCodexNames[] = {
    {"codex.easteregg", "Secrets and easter eggs"}, {"codex.portal", "Vice City portal (2002)"}, {"codex.gang", "Gang operations"}, {"codex.bank", "Banks and vaults"},
    {"codex.safe", "Safes"}, {"codex.payday", "Loan sharks"}, {"codex.smash", "Smash and grab"}, {"codex.store", "Stores to rob"}, {"codex.fence", "Fences and Pay 'n' Spray"},
    {"codex.kittylab", "Kitty Litter labs"}, {"codex.weapon", "Weapons to pick up"}, {"codex.loot", "Yellow boxes"}, {"codex.flamingo", "Cocaine flamingos"},
    {"codex.card", "Trading cards"}, {"codex.scoop", "SCOOP containers"}, {"codex.waink", "WAiNK photos"}, {"codex.magazine", "Magazines, books and comics"},
    {"codex.underwater", "Underwater discoveries"}, {"codex.playlist", "Unique playlists"}, {"codex.doubloon", "Doubloons"}, {"codex.watch", "Luxury watches"},
    {"codex.clothing", "Clothes to pick up"}, {"codex.package", "Hidden packages"}, {"codex.meteorite", "Meteorites"}, {"codex.treasure", "Treasures"},
    {"codex.bottle", "Messages in bottles"}, {"codex.bookswap", "Book swaps"}, {"codex.mural", "1010 murals"}, {"codex.streetart", "Ahol street art"},
    {"codex.vehicle", "Special vehicles"}, {"codex.meditation", "Meditation spots"}, {"codex.hoop", "Basketball hoops"}, {"codex.stunt", "Stunt jumps"},
    {"codex.race", "Races"}, {"codex.drone", "Drone races"}, {"codex.range", "Shooting ranges"}, {"codex.arcade", "Arcades, pool and mini golf"},
    {"codex.basejump", "BASE jumps and skydiving"}, {"codex.fishing", "Fishing spots"}, {"codex.hunting", "Hunting"}, {"codex.bret", "Bret's targets"},
    {"codex.leisure", "Leisure and sport"}, {"codex.safehouse", "Safehouses"}, {"codex.shop", "Shops and services"}, {"codex.landmark", "Landmarks"},
};

std::string groupText(std::string_view name) {
    for (const GroupName& group : kGroupNames)
        if (name == group.name) return tr(group.key, group.name);
    return std::string(name);
}

std::vector<std::string> groupsOf(Span<CatalogEntry> list) {
    std::vector<std::string> out;
    for (const CatalogEntry& entry : list)
        if (out.empty() || out.back() != entry.group) out.emplace_back(entry.group);
    return out;
}

void refused(App& app) { app.notices.push(NoticeKind::Error, tr("game.refused_any", "The game didn't do it. The reason is in ViceHook.log.")); }

int g_women;
bool g_playing;
std::set<size_t> g_been;  // os lugares do guia já visitados desde que o jogo abriu
struct Tune { double speed = 1, grip = 1, brakes = 1; } g_tune;

std::string setName(const char* key, const char* english, int number) { return fillIn(tr(key, english), std::to_string(number)); }

// Uma página de coisas guardadas: usar, e apagar a última.
void savedRows(App& app, Page& page, std::vector<SavedSet>& list, const char* key, const char* english, std::function<void(const SavedSet&)> use) {
    for (const SavedSet& set : list) page.action(setName(key, english, set.number), {}, [set, use] { use(set); });
    if (list.empty()) return;
    page.action(tr("saved.forget", "Delete the last one saved"), {}, [&app, &list] {
        list.pop_back();
        app.saveSets();
        app.menu.refresh();
    });
}

void keepSet(App& app, std::vector<SavedSet>& list, SavedSet set, const char* key, const char* english) {
    set.number = nextSetNumber(list);
    app.notices.push(NoticeKind::Done, fillIn(tr("teleport.saved.done", "{0} saved."), setName(key, english, set.number)));
    list.push_back(std::move(set));
    app.saveSets();
    app.menu.refresh();
}

// Uma lista grande dividida em páginas, uma por grupo.
void catalog(App& app, const std::string& id, std::function<std::string()> title, Span<CatalogEntry> list, std::function<void(App&, const CatalogEntry&)> use) {
    const std::vector<std::string> groups = groupsOf(list);
    app.menu.define(id, {title, [id, groups](Page& page) {
        for (size_t i = 0; i < groups.size(); i++) page.link(groupText(groups[i]), {}, id + "." + std::to_string(i));
    }});
    for (size_t i = 0; i < groups.size(); i++)
        app.menu.define(id + "." + std::to_string(i), {[name = groups[i]] { return groupText(name); }, [&app, list, name = groups[i], use](Page& page) {
            for (const CatalogEntry& entry : list)
                if (name == entry.group) page.action(entry.name, {}, [&app, entry, use] { use(app, entry); });
        }});
}

std::string modelName(uint64_t model) {
    for (const PersonModel& who : knownPeople()) if (modelKey(who.model) == model) return who.name;
    for (const PersonModel& who : storyPeople()) if (modelKey(who.model) == model) return who.name;
    for (const char* who : streetPeople()) if (modelKey(who) == model) return who;
    for (const CatalogEntry& animal : animalModels()) if (modelKey(animal.id) == model) return animal.name;
    char text[24];
    snprintf(text, sizeof(text), "%016llx", static_cast<unsigned long long>(model));
    return text;
}

void defineLooks(App& app) {
    app.menu.define("wardrobe", {[] { return tr("wardrobe.title", "Clothes for the wardrobe"); }, [](Page& page) {
        page.list(tr("wardrobe.who", "For"), tr("wardrobe.help", "The piece goes to your wardrobe. Wear it at a safehouse."),
                  {tr("wardrobe.men", "Men"), tr("wardrobe.women", "Women")}, [] { return g_women; }, [](int index) { g_women = index; });
        const std::vector<std::string> groups = groupsOf(clothes());
        std::string last;
        for (const std::string& group : groups) {
            const std::string kind = group.substr(0, group.find('|'));
            if (kind != last) page.link(groupText(kind), {}, "wardrobe." + kind);
            last = kind;
        }
    }});
    std::set<std::string> kinds;
    for (const std::string& group : groupsOf(clothes())) kinds.insert(group.substr(0, group.find('|')));
    for (const std::string& kind : kinds)
        app.menu.define("wardrobe." + kind, {[kind] { return groupText(kind); }, [&app, kind](Page& page) {
            const std::string group = kind + (g_women ? "|women" : "|men");
            for (const CatalogEntry& piece : clothes()) {
                if (group != piece.group) continue;
                page.action(piece.name, tr("wardrobe.help", "The piece goes to your wardrobe. Wear it at a safehouse."), [&app, piece] {
                    app.jobs.start([&app, piece] {
                        if (!hookExtras().giveItem) return tellOldHook(app);
                        if (hookExtras().giveItem(PLAYER::PLAYER_PED_ID(), joaat(piece.id), 1))
                            app.notices.push(NoticeKind::Done, fillIn(tr("wardrobe.done", "{0} is in your wardrobe."), piece.name));
                        else refused(app);
                    });
                });
            }
            if (page.items.empty()) page.info(tr("recent.none", "Nothing yet"), {});
        }});
    app.menu.define("worn", {[] { return tr("worn.title", "What I'm wearing"); }, [&app](Page& page) {
        for (const WornPiece& piece : wornPieces(PLAYER::PLAYER_PED_ID())) {
            char number[16];
            snprintf(number, sizeof(number), "%08x", piece.item);
            std::string name = number;
            for (const CatalogEntry& entry : clothes())
                if (joaat(entry.id) == piece.item) name = entry.name;
            page.action(name, tr("worn.help", "Takes this piece off."), [&app, item = piece.item] {
                app.jobs.start([&app, item] {
                    if (!takeOff(PLAYER::PLAYER_PED_ID(), item)) refused(app);
                    app.menu.refresh();
                });
            });
        }
        if (page.items.empty()) page.info(tr("recent.none", "Nothing yet"), {});
    }});
    app.menu.define("looks", {[] { return tr("looks.title", "Saved looks"); }, [&app](Page& page) {
        page.action(tr("looks.save", "Save my look"), tr("looks.save.help", "Every piece, hair included. It stays saved after the game closes."), [&app] {
            app.jobs.start([&app] {
                auto look = copyLook(PLAYER::PLAYER_PED_ID());
                if (look) keepSet(app, app.looks, std::move(*look), "looks.one", "Look {0}");
                else refused(app);
            });
        });
        savedRows(app, page, app.looks, "looks.one", "Look {0}", [&app](const SavedSet& look) {
            app.jobs.start([&app, look] {
                const int worn = wearLook(PLAYER::PLAYER_PED_ID(), look), all = static_cast<int>(look.ids.size() / 3);
                if (worn < 0) return tellOldHook(app);
                app.notices.push(worn == all ? NoticeKind::Done : NoticeKind::Info, fillIn(tr("looks.worn", "Pieces on: {0} of {1}."), std::to_string(worn), std::to_string(all)));
            });
        });
    }});
}

void defineInspector(App& app) {
    app.menu.define("inspector", {[] { return tr("inspector.title", "Inspector"); }, [&app](Page& page) {
        const auto choose = [&app](bool aimed) {
            app.jobs.start([&app, aimed] {
                tellPeople(app, app.people.choose(aimed));
                app.menu.refresh();
            });
        };
        page.action(tr("inspector.near", "Pick whoever is closest"), {}, [choose] { choose(false); });
        page.action(tr("inspector.aimed", "Pick who I'm aiming at"), tr("people.attack.help", "Aim at someone before you open the menu."), [choose] { choose(true); });
        const Ped who = app.people.chosen();
        if (!who.valid() || !ENTITY::DOES_ENTITY_EXIST(who)) return;
        const uint64_t model = vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, who);
        page.info(tr("inspector.model", "Model"), modelName(model));
        page.info(tr("inspector.health", "Health"), {});
        page.items.back().live = [who] {
            return ENTITY::DOES_ENTITY_EXIST(who) ? std::to_string(ENTITY::GET_ENTITY_HEALTH(who)) + " / " + std::to_string(ENTITY::GET_ENTITY_MAX_HEALTH(who, FALSE)) : std::string("-");
        };
        const auto act = [&](std::string label, ChosenAct what) {
            page.action(std::move(label), {}, [&app, what] {
                app.jobs.start([&app, what] {
                    tellPeople(app, app.people.toChosen(what));
                    if (what == ChosenAct::Delete) app.menu.refresh();
                });
            });
        };
        act(tr("player.heal", "Heal"), ChosenAct::Heal);
        act(tr("inspector.freeze", "Freeze or let go"), ChosenAct::Freeze);
        act(tr("inspector.clone", "Clone"), ChosenAct::Clone);
        act(tr("inspector.bring", "Bring here"), ChosenAct::Bring);
        act(tr("inspector.go", "Go there"), ChosenAct::GoTo);
        act(tr("inspector.recruit", "Make a bodyguard"), ChosenAct::Recruit);
        act(tr("people.hands_up", "Hands up"), ChosenAct::HandsUp);
        act(tr("inspector.attack", "Attack me"), ChosenAct::Attack);
        act(tr("inspector.kill", "Knock out for good"), ChosenAct::Kill);
        act(tr("inspector.delete", "Remove"), ChosenAct::Delete);
        page.action(tr("inspector.wear", "Copy the outfit"), {}, [&app, who] {
            app.jobs.start([&app, who] {
                const auto look = copyLook(who);
                if (!look || wearLook(PLAYER::PLAYER_PED_ID(), *look) <= 0) refused(app);
            });
        });
        page.action(tr("inspector.save", "Save this person"), {}, [&app, who, model] {
            app.jobs.start([&app, who, model] {
                auto look = copyLook(who);
                keepSet(app, app.cast, look ? std::move(*look) : SavedSet{0, model, {}}, "cast.one", "Person {0}");
            });
        });
    }});
    app.menu.define("cast", {[] { return tr("cast.title", "Saved people"); }, [&app](Page& page) {
        if (app.cast.empty()) page.info(tr("recent.none", "Nothing yet"), {}, tr("cast.help", "Pick someone in the Inspector and save them."));
        savedRows(app, page, app.cast, "cast.one", "Person {0}", [&app](const SavedSet& who) {
            app.jobs.start([&app, who] { tellPeople(app, app.people.createDressed(who)); });
        });
    }});
}

void defineSavedScenes(App& app) {
    app.menu.define("scenery", {[] { return tr("scenery.title", "Saved builds"); }, [&app](Page& page) {
        page.action(tr("scenery.save", "Save the objects I placed"), {}, [&app] {
            app.jobs.start([&app] {
                SavedSet set = app.people.copyObjects();
                if (set.ids.empty()) return tellPeople(app, PeopleResult::Nobody);
                keepSet(app, app.scenery, std::move(set), "scenery.one", "Build {0}");
            });
        });
        savedRows(app, page, app.scenery, "scenery.one", "Build {0}", [&app](const SavedSet& set) {
            app.jobs.start([&app, set] { tellPeople(app, app.people.placeAll(set)); });
        });
    }});
    app.menu.define("moments", {[] { return tr("moments.title", "My moments"); }, [&app](Page& page) {
        page.action(tr("moments.save", "Save this moment"), tr("moments.save.help", "Keeps the place, the time and the weather you picked."), [&app] {
            const auto here = app.teleport.here();
            if (!here) return tellPeople(app, PeopleResult::NoPlayer);
            const float numbers[] = {here->x, here->y, here->z, here->heading};
            SavedSet set{0, 0, std::vector<uint32_t>(6)};
            memcpy(set.ids.data(), numbers, sizeof(numbers));
            set.ids[4] = static_cast<uint32_t>(clockHour());
            set.ids[5] = static_cast<uint32_t>(app.weatherPick);
            keepSet(app, app.moments, std::move(set), "moments.one", "Moment {0}");
        });
        savedRows(app, page, app.moments, "moments.one", "Moment {0}", [&app](const SavedSet& set) {
            app.jobs.start([&app, set] {
                if (set.ids.size() < 6) return;
                float numbers[4];
                memcpy(numbers, set.ids.data(), sizeof(numbers));
                app.teleport.to(Place{0, numbers[0], numbers[1], numbers[2], numbers[3]});
                setClockHour(static_cast<int>(set.ids[4] % 24));
                pickWeather(app, static_cast<int>(set.ids[5]));
            });
        });
    }});
}

void defineCodex(App& app) {
    app.menu.define("codex", {[] { return tr("codex.title", "VIce Codex guide"); }, [&app](Page& page) {
        page.toggle(tr("codex.live", "Share my position"), tr("codex.live.help", "Writes where you are to live.json, on this PC only, for VIce Codex to follow on its map."),
                    [&app] { return app.settings.shareLive; }, [&app](bool on) {
                        app.settings.shareLive = on;
                        app.save("vm.share_live", on ? "1" : "0");
                    });
        page.link(tr("codes.title", "Safe codes"), {}, "codes");
        page.header(tr("codex.places", "Places"));
        for (size_t i = 0; i < std::size(kCodexNames); i++) {
            int count = 0;
            for (const CodexPlace& place : codexPlaces()) count += place.kind == static_cast<int>(i);
            page.link(tr(kCodexNames[i].key, kCodexNames[i].name), fillIn(tr("codex.count", "Places: {0}."), std::to_string(count)), "codex." + std::to_string(i));
        }
    }});
    for (size_t i = 0; i < std::size(kCodexNames); i++) {
        const int kind = static_cast<int>(i);
        app.menu.define("codex." + std::to_string(i), {[kind] { return tr(kCodexNames[kind].key, kCodexNames[kind].name); }, [&app, kind](Page& page) {
            page.action(tr("codex.nearest", "Go to the closest one"), tr("codex.nearest.help", "Each time, the next one you haven't been to since the game opened."), [&app, kind] {
                app.jobs.start([&app, kind] {
                    const auto here = app.teleport.here();
                    if (!here) return tellTeleport(app, TeleportResult::NoPlayer);
                    size_t best = codexPlaces().size();
                    float least = 0;
                    for (size_t at = 0; at < codexPlaces().size(); at++) {
                        const CodexPlace& place = codexPlaces()[at];
                        if (place.kind != kind || g_been.count(at)) continue;
                        const float away = std::hypot(place.x - here->x, place.y - here->y);
                        if (best == codexPlaces().size() || away < least) best = at, least = away;
                    }
                    if (best == codexPlaces().size()) return tellPeople(app, PeopleResult::Nobody);
                    g_been.insert(best);
                    app.notices.push(NoticeKind::Info, codexPlaces()[best].name);
                    tellTeleport(app, app.teleport.toSpot(codexPlaces()[best].x, codexPlaces()[best].y));
                });
            });
            page.toggle(tr("codex.show", "Show the ones around me"), tr("codex.show.help", "Marks them on the screen, up to 400 metres away."),
                        [&app, kind] { return app.settings.cheats.guide == kind; }, [&app, kind](bool on) { app.settings.cheats.guide = on ? kind : -1; });
            page.header(tr("codex.places", "Places"));
            for (const CodexPlace& place : codexPlaces())
                if (place.kind == kind)
                    page.action(place.name, {}, [&app, place] { app.jobs.start([&app, place] { tellTeleport(app, app.teleport.toSpot(place.x, place.y)); }); });
        }});
    }
    app.menu.define("codes", {[] { return tr("codes.title", "Safe codes"); }, [](Page& page) {
        for (const CodexCode& code : codexCodes()) page.info(code.name, code.codes, code.area);
    }});
}

void defineVehicleExtras(App& app) {
    app.menu.define("parts", {[] { return tr("parts.title", "Body parts"); }, [&app](Page& page) {
        const Vehicle vehicle = currentVehicle();
        const uint64_t model = vehicle.valid() ? vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, vehicle) : 0;
        std::string mine;
        for (const VehicleModel& known : vehicleModels())
            if (model && modelKey(known.model) == model) mine = known.model;
        for (const bool common : {false, true})
            for (const CatalogEntry& part : bodyParts())
                if (common ? model && part.group[0] == '*' : mine == part.group)
                    page.action(part.name, {}, [&app, part] { app.jobs.start([&app, part] { tellWork(app, fitPart(joaat(part.id))); }); });
        if (page.items.empty()) page.info(tr("vehicles.none", "There is no vehicle for that right now."), {});
    }});
    app.menu.define("tune", {[] { return tr("tune.title", "Controls and tuning"); }, [&app](Page& page) {
        const std::string mine = tr("vehicles.repair.help", "Works on the vehicle you are in, or on the last one you drove.");
        page.header(tr("tune.handling", "Tuning"));
        const auto number = [&](std::string label, double Tune::*which) {
            page.number(std::move(label), mine, 0.5, 3, 0.25, [which] { return g_tune.*which; }, [&app, which](double value) {
                g_tune.*which = value;
                app.jobs.start([&app] {
                    const VehicleResult result = tuneVehicle(g_tune.speed, g_tune.grip, g_tune.brakes);
                    if (result == VehicleResult::Refused) return refused(app);
                    if (result != VehicleResult::Done) tellVehicle(app, result, {});
                });
            }, times);
        };
        number(tr("tune.speed", "Top speed"), &Tune::speed);
        number(tr("tune.grip", "Grip"), &Tune::grip);
        number(tr("tune.brakes", "Brakes"), &Tune::brakes);
        cheat(app, page, tr("tune.fuel", "Endless fuel"), {}, &Cheats::endlessFuel);
        cheat(app, page, tr("tune.jump", "Jump with J"), tr("tune.jump.help", "Press J at the wheel, with the menu closed."), &Cheats::vehicleJump);
        page.header(tr("tune.controls", "Controls"));
        const auto trick = [&](std::string label, VehicleTrick what) {
            page.action(std::move(label), mine, [&app, what] {
                app.jobs.start([&app, what] {
                    const VehicleResult result = vehicleTrick(what);
                    if (result != VehicleResult::Done) tellVehicle(app, result, {});
                });
            });
        };
        trick(tr("tune.fill", "Fill the tank"), VehicleTrick::Fuel);
        trick(tr("tune.tires", "Fix the tires"), VehicleTrick::FixTires);
        trick(tr("tune.open", "Open the doors"), VehicleTrick::OpenDoors);
        trick(tr("tune.shut", "Close the doors"), VehicleTrick::ShutDoors);
        trick(tr("tune.lock", "Lock"), VehicleTrick::Lock);
        trick(tr("tune.unlock", "Unlock"), VehicleTrick::Unlock);
        trick(tr("tune.siren_on", "Siren on"), VehicleTrick::SirenOn);
        trick(tr("tune.siren_off", "Siren off"), VehicleTrick::SirenOff);
        trick(tr("tune.engine_on", "Start the engine"), VehicleTrick::EngineOn);
        trick(tr("tune.engine_off", "Stop the engine"), VehicleTrick::EngineOff);
        trick(tr("tune.eject", "Eject me"), VehicleTrick::Eject);
        trick(tr("tune.explode", "Blow it up"), VehicleTrick::Explode);
        trick(tr("tune.delete", "Remove this vehicle"), VehicleTrick::Delete);
    }});
    app.menu.define("plate", {[] { return tr("plate.title", "License plate"); }, [&app](Page& page) {
        page.info(tr("plate.text", "Text"), app.plate.empty() ? "..." : app.plate, tr("plate.help", "Type up to 8 letters and numbers. It goes on the next vehicles you create."));
        page.action(tr("typed.done", "Done"), tr("typed.done.help", "Goes back and keeps what you typed."), [&app] { app.menu.handle({Nav::Back, 0}); });
        page.action(tr("search.clear", "Clear"), {}, [&app] {
            app.plate.clear();
            app.menu.refresh();
        });
    }});
    app.menu.define("byname", {[] { return tr("byname.title", "Create by name"); }, [&app](Page& page) {
        page.info(tr("byname.text", "Model name"), app.modelText.empty() ? "..." : app.modelText, tr("byname.help", "Type the game's own name, such as prop_am_bench_05a."));
        const auto create = [&](std::string label, auto work) {
            page.action(std::move(label), {}, [&app, work] {
                if (!app.modelText.empty()) app.jobs.start([&app, work, key = modelKey(app.modelText)] { work(key); });
            });
        };
        create(tr("byname.vehicle", "As a vehicle"), [&app](uint64_t key) {
            SpawnOptions options;
            options.inside = app.settings.spawnInside;
            options.replace = app.settings.spawnReplace;
            options.clean = app.settings.spawnClean;
            tellVehicle(app, app.vehicles.create(key, options), fillIn(tr("vehicles.done", "{0} delivered."), app.modelText));
        });
        create(tr("byname.person", "As a person or animal"), [&app](uint64_t key) { tellPeople(app, app.people.create(key, false, 0)); });
        create(tr("byname.object", "As an object"), [&app](uint64_t key) { tellPeople(app, app.people.placeObject(key)); });
        page.action(tr("typed.done", "Done"), tr("typed.done.help", "Goes back and keeps what you typed."), [&app] { app.menu.handle({Nav::Back, 0}); });
        page.action(tr("search.clear", "Clear"), {}, [&app] {
            app.modelText.clear();
            app.menu.refresh();
        });
    }});
}

void defineSystem(App& app) {
    app.menu.define("radio", {[] { return tr("radio.title", "Radio"); }, [&app](Page& page) {
        page.info(tr("radio.now", "Playing now"), {});
        page.items.back().live = [] {
            const uint32_t now = hookExtras().radioStationNow ? hookExtras().radioStationNow() : 0;
            for (const CatalogEntry& station : stations())
                if (now && joaat(station.id) == now) return std::string(station.name);
            return std::string("-");
        };
        page.action(tr("world.skip", "Skip the song"), tr("world.skip.help", "Works with the radio on."), [] { skipSong(); });
        for (const CatalogEntry& station : stations())
            page.action(station.name, tr("radio.help", "Tunes the radio of the car you are in."), [&app, station] {
                app.jobs.start([&app, station] {
                    if (!hookExtras().radioStationTune) return tellOldHook(app);
                    if (!hookExtras().radioStationTune(joaat(station.id))) refused(app);
                });
            });
    }});
    app.menu.define("remote", {[] { return tr("remote.title", "Phone control"); }, [&app](Page& page) {
        page.toggle(tr("remote.on", "Turn on"), tr("remote.on.help", "Only on your home network and until the game closes. Windows may ask to allow it: choose private networks."),
                    [&app] { return app.remote.running(); }, [&app](bool on) {
                        if (!on) app.remote.stop();
                        else if (!hookExtras().unloadHandlerRegister) tellOldHook(app);  // sem o aviso de descarga, não é seguro
                        else if (!app.remote.start()) app.notices.push(NoticeKind::Error, tr("remote.failed", "It couldn't start. Check that the PC is on your home network."));
                        app.menu.refresh();
                    });
        if (app.remote.running()) page.info(tr("remote.scan", "Scan the code with your phone"), {}, app.remote.address());
    }});
    app.menu.define("diagnostics", {[] { return tr("diagnostics.title", "Diagnostics"); }, [&app](Page& page) {
        const HookExtras& hook = hookExtras();
        page.info("VIceMenu", VICEMENU_VERSION);
        const uint32_t version = hook.getHookVersion ? hook.getHookVersion() : 0;
        page.info("ViceHook", version ? std::to_string(version >> 16) + "." + std::to_string((version >> 8) & 255) + "." + std::to_string(version & 255) : "-");
        char build[64] = {};
        if (hook.getGameBuildName) hook.getGameBuildName(build, sizeof(build));
        page.info(tr("diagnostics.game", "Game"), build[0] ? build : "-");
        page.info(tr("diagnostics.functions", "ViceHook functions"), app.missingFunctions().empty() ? tr("diagnostics.good", "All there") : app.missingFunctions(),
                  tr("diagnostics.help", "What is missing here doesn't work in this game or with this ViceHook."));
        const auto here = app.teleport.here();
        if (here) page.info(tr("diagnostics.place", "Position"), std::to_string(static_cast<int>(here->x)) + ", " + std::to_string(static_cast<int>(here->y)) + ", " + std::to_string(static_cast<int>(here->z)));
        page.info(tr("diagnostics.made", "Created by the menu"), std::to_string(app.people.guards() + app.people.others() + app.people.objects()));
    }});
}

}  // namespace

void defineExtraPages(App& app) {
    defineLooks(app);
    defineInspector(app);
    defineSavedScenes(app);
    defineCodex(app);
    defineVehicleExtras(app);
    defineSystem(app);
    catalog(app, "props", [] { return tr("props.title", "Every object"); }, props(), [](App& a, const CatalogEntry& entry) {
        a.jobs.start([&a, entry] { tellPeople(a, a.people.placeObject(modelKey(entry.id))); });
    });
    catalog(app, "beasts", [] { return tr("beasts.title", "Every animal"); }, animalModels(), [](App& a, const CatalogEntry& entry) {
        a.jobs.start([&a, entry] { tellPeople(a, a.people.create(modelKey(entry.id), false, 0)); });
    });
    catalog(app, "clips", [] { return tr("clips.title", "Every animation"); }, clips(), [](App& a, const CatalogEntry& entry) {
        a.jobs.start([&a, entry] {
            g_playing = playClip(PLAYER::PLAYER_PED_ID(), entry.id);
            if (!g_playing) refused(a);
        });
    });
    catalog(app, "map", [] { return tr("map.title", "Cities and gas stations"); }, mapPlaces(), [](App& a, const CatalogEntry& entry) {
        float x = 0, y = 0;
        if (sscanf(entry.id, "%f %f", &x, &y) == 2) a.jobs.start([&a, x, y] { tellTeleport(a, a.teleport.toSpot(x, y)); });
    });
}

}  // namespace vicemenu
