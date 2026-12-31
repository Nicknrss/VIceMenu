#include "game/workshop.h"
#include "game/weapons.h"

#include <algorithm>

#include "core/app.h"
#include "i18n/texts.h"
#include "pages/pages.h"

namespace vicemenu {

namespace {

struct Paint { const char* key; const char* name; uint32_t rgb; };
constexpr Paint kPaints[] = {
    {"color.black", "Black", 0x0A0A0A}, {"color.white", "White", 0xF4F4F4}, {"color.silver", "Silver", 0xB4B8BC}, {"color.gray", "Gray", 0x55585C},
    {"color.red", "Red", 0xB5121B}, {"color.orange", "Orange", 0xF26A1B}, {"color.yellow", "Yellow", 0xF6C915}, {"color.gold", "Gold", 0xB08D3C},
    {"color.green", "Green", 0x1E7A35}, {"color.turquoise", "Turquoise", 0x1FB5A8}, {"color.light_blue", "Light blue", 0x5DB4E6}, {"color.blue", "Blue", 0x1746A2},
    {"color.purple", "Purple", 0x5B2A86}, {"color.pink", "Pink", 0xFF5FA2}, {"color.brown", "Brown", 0x5A3A22},
};
// Na ordem das tabelas do ViceHook: azul, branco, rosa, verde
constexpr Paint kNeonNames[] = {{"color.blue", "Blue", 0}, {"color.white", "White", 0}, {"color.pink", "Pink", 0}, {"color.green", "Green", 0}};

struct Picks { int paint[5] = {-1, -1, -1, -1, -1}; int neon = 0, engine = 0, gearbox = 0, suspension = 0; int rgb[3] = {128, 128, 128}; };
Picks g_picks;

}  // namespace

void tellWork(App& app, WorkResult result, const std::string& done) {
    switch (result) {
        case WorkResult::Done:
            if (!done.empty()) app.notices.push(NoticeKind::Done, done);
            return;
        case WorkResult::NoVehicle: return app.notices.push(NoticeKind::Info, tr("vehicles.none", "There is no vehicle for that right now."));
        case WorkResult::OldHook: return tellOldHook(app);
        case WorkResult::Refused: return app.notices.push(NoticeKind::Error, tr("workshop.refused", "This part didn't go on this vehicle."));
    }
}

namespace {

template <class Work>
void start(App& app, Work work, std::string done = {}) {
    app.jobs.start([&app, work, done] { tellWork(app, work(), done); });
}

std::string slotName(int slot) {
    if (slot > 1) return fillIn(tr("workshop.slot", "Color {0}"), std::to_string(slot + 1));
    return slot ? tr("workshop.second", "Second color") : tr("workshop.first", "Main color");
}
std::string signedNumber(double value) { return (value > 0 ? "+" : "") + std::to_string(static_cast<int>(value)); }
std::string level(double value) { return value == 0 ? tr("workshop.stock", "Stock") : std::to_string(static_cast<int>(value)); }

std::string nameOf(const SavedSet& saved) {
    for (const VehicleModel& vehicle : vehicleModels())
        if (modelKey(vehicle.model) == saved.model) return std::string(vehicle.name) + " (" + std::to_string(saved.number) + ")";
    return fillIn(tr("garage.vehicle", "Vehicle {0}"), std::to_string(saved.number));
}

void createSaved(App& app, const SavedSet& saved) {
    app.jobs.start([&app, saved] {
        SpawnOptions options;
        options.inside = app.settings.spawnInside;
        options.replace = app.settings.spawnReplace;
        options.clean = false;  // o que foi guardado já diz se há rastreador
        const VehicleResult result = app.vehicles.create(saved.model, options);
        if (result == VehicleResult::Done) dress(app.vehicles.last(), saved);
        tellVehicle(app, result, fillIn(tr("vehicles.done", "{0} delivered."), nameOf(saved)));
    });
}

void createArmoured(App& app, const char* model, const char* name) {
    app.jobs.start([&app, model, name] {
        SpawnOptions options;
        options.inside = app.settings.spawnInside;
        options.replace = app.settings.spawnReplace;
        options.clean = app.settings.spawnClean;
        const VehicleResult result = app.vehicles.create(modelKey(model), options);
        if (result == VehicleResult::Done) armourVehicle(app.vehicles.last());
        tellVehicle(app, result, fillIn(tr("vehicles.done", "{0} delivered."), name));
    });
}

void partList(App& app, Page& page, Span<PartModel> parts) {
    for (const PartModel& part : parts) page.action(part.name, {}, [&app, part] { start(app, [part] { return fitPart(part.part); }); });
}

}  // namespace

void defineWorkshopPages(App& app) {
    app.menu.define("workshop", {[] { return tr("workshop.title", "Workshop"); }, [&app](Page& page) {
        const std::string mine = tr("vehicles.repair.help", "Works on the vehicle you are in, or on the last one you drove.");
        std::vector<std::string> colors;
        for (const Paint& color : kPaints) colors.push_back(tr(color.key, color.name));
        page.header(tr("workshop.paint", "Paint"));
        for (int slot = 0; slot < 5; slot++)
            page.list(slotName(slot), mine, colors, [slot] { return g_picks.paint[slot]; },
                      [&app, slot](int index) {
                          g_picks.paint[slot] = index;
                          start(app, [slot, index] { return paint(slot + 1, kPaints[index].rgb); });
                      });
        page.link(tr("workshop.custom", "Your own color"), tr("workshop.custom.help", "Mix red, green and blue. The game uses its closest paint."), "workshop.color");
        page.header(tr("workshop.look", "Look"));
        page.link(tr("parts.title", "Body parts"), mine, "parts");
        page.link(tr("workshop.rims", "Wheels"), mine, "workshop.rims");
        page.link(tr("workshop.tint", "Window tint"), mine, "workshop.tint");
        std::vector<std::string> neon{tr("workshop.none", "None")};
        for (const Paint& color : kNeonNames) neon.push_back(tr(color.key, color.name));
        page.list(tr("workshop.neon", "Neon lights"), mine, neon, [] { return g_picks.neon; }, [&app](int index) {
            g_picks.neon = index;
            start(app, [index] { return setNeon(index - 1); });
        });
        page.header(tr("workshop.performance", "Performance"));
        page.number(tr("workshop.engine", "Engine"), mine, 0, 4, 1, [] { return g_picks.engine; }, [&app](double value) {
            g_picks.engine = static_cast<int>(value);
            start(app, [] { return setEngine(g_picks.engine); });
        }, level);
        page.number(tr("workshop.gearbox", "Gearbox"), mine, 0, 3, 1, [] { return g_picks.gearbox; }, [&app](double value) {
            g_picks.gearbox = static_cast<int>(value);
            start(app, [] { return setGearbox(g_picks.gearbox); });
        }, level);
        page.number(tr("workshop.suspension", "Ride height"), mine, -30, 30, 1, [] { return g_picks.suspension; }, [&app](double value) {
            g_picks.suspension = static_cast<int>(value);
            start(app, [] { return setSuspension(g_picks.suspension); });
        }, signedNumber);
        page.action(tr("workshop.nitro", "Fit nitro"), mine, [&app] { start(app, [] { return fitPart(joaat("nitrous_boost_basic")); }, tr("workshop.fitted", "Fitted.")); });
        page.action(tr("workshop.stock_back", "Undo what I changed"), tr("workshop.stock_back.help", "Puts back the parts it had before you came here."),
                    [&app] { start(app, restoreStock); });
        page.action(tr("workshop.armour", "Armor it"), tr("workshop.armour.help", "Bulletproof tires and a stronger body."),
                    [&app] { start(app, armour, tr("workshop.fitted", "Fitted.")); });
    }});
    app.menu.define("workshop.color", {[] { return tr("workshop.custom", "Your own color"); }, [&app](Page& page) {
        const std::string names[] = {tr("color.red", "Red"), tr("color.green", "Green"), tr("color.blue", "Blue")};
        for (int i = 0; i < 3; i++)
            page.number(names[i], {}, 0, 255, 5, [i] { return g_picks.rgb[i]; }, [i](double value) { g_picks.rgb[i] = static_cast<int>(value); });
        for (int slot = 0; slot < 5; slot++)
            page.action(fillIn(tr("workshop.apply", "Paint: {0}"), slotName(slot)), {}, [&app, slot] {
                g_picks.paint[slot] = -1;
                const uint32_t rgb = static_cast<uint32_t>(g_picks.rgb[0] << 16 | g_picks.rgb[1] << 8 | g_picks.rgb[2]);
                start(app, [slot, rgb] { return paint(slot + 1, rgb); });
            });
    }});
    app.menu.define("workshop.rims", {[] { return tr("workshop.rims", "Wheels"); }, [&app](Page& page) { partList(app, page, rims()); }});
    app.menu.define("workshop.tint", {[] { return tr("workshop.tint", "Window tint"); }, [&app](Page& page) { partList(app, page, tints()); }});

    app.menu.define("garage", {[] { return tr("garage.title", "Saved vehicles"); }, [&app](Page& page) {
        page.action(tr("garage.save", "Save this vehicle"), tr("garage.save.help", "Keeps the model with its paint and parts."), [&app] {
            app.jobs.start([&app] {
                auto saved = copyVehicle();
                if (!saved) return tellWork(app, WorkResult::NoVehicle);
                saved->number = nextSetNumber(app.garage);
                app.notices.push(NoticeKind::Done, fillIn(tr("teleport.saved.done", "{0} saved."), nameOf(*saved)));
                app.garage.push_back(std::move(*saved));
                app.saveSets();
                app.menu.refresh();
            });
        });
        for (const SavedSet& saved : app.garage) page.action(nameOf(saved), {}, [&app, saved] { createSaved(app, saved); });
        if (!app.garage.empty()) page.link(tr("garage.forget", "Delete a vehicle"), {}, "garage.forget");
    }});
    app.menu.define("garage.forget", {[] { return tr("garage.forget", "Delete a vehicle"); }, [&app](Page& page) {
        for (const SavedSet& saved : app.garage)
            page.action(nameOf(saved), tr("teleport.forget.help", "Deletes it right away."), [&app, number = saved.number] {
                app.garage.erase(std::remove_if(app.garage.begin(), app.garage.end(), [number](const SavedSet& s) { return s.number == number; }), app.garage.end());
                app.saveSets();
                app.menu.refresh();
            });
    }});
    app.menu.define("special", {[] { return tr("special.title", "Special vehicles"); }, [&app](Page& page) {
        const std::string help = tr("special.help", "Comes armored: bulletproof tires and a stronger body.");
        page.action("Gauntlet Hellfire", help, [&app] { createArmoured(app, "gauntlet4", "Gauntlet Hellfire"); });
        page.action("Zorrusso", help, [&app] { createArmoured(app, "zorrusso", "Zorrusso"); });
        page.action("Tempesta", help, [&app] { createArmoured(app, "tempesta", "Tempesta"); });
    }});
}

}  // namespace vicemenu
