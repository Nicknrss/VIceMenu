#include <string>

#include "core/app.h"
#include "game/models.h"
#include "i18n/texts.h"
#include "pages/pages.h"

namespace vicemenu {

namespace {

std::string groupName(int group) {
    switch (static_cast<VehicleGroup>(group)) {
        case VehicleGroup::Super: return tr("vehicles.super", "Supercars");
        case VehicleGroup::Sports: return tr("vehicles.sports", "Sports cars");
        case VehicleGroup::Muscle: return tr("vehicles.muscle", "Muscle cars");
        case VehicleGroup::Coupes: return tr("vehicles.coupes", "Coupés");
        case VehicleGroup::Sedans: return tr("vehicles.sedans", "Sedans");
        case VehicleGroup::Suvs: return tr("vehicles.suvs", "SUVs and off-road");
        case VehicleGroup::Pickups: return tr("vehicles.pickups", "Pickups");
        case VehicleGroup::Vans: return tr("vehicles.vans", "Vans");
        case VehicleGroup::Bikes: return tr("vehicles.bikes", "Motorcycles and bicycles");
        case VehicleGroup::Utility: return tr("vehicles.utility", "Utility");
        case VehicleGroup::Trucks: return tr("vehicles.trucks", "Trucks, buses and machines");
        case VehicleGroup::Emergency: return tr("vehicles.emergency", "Police and rescue");
        case VehicleGroup::Military: return tr("vehicles.military", "Military");
        case VehicleGroup::Aircraft: return tr("vehicles.aircraft", "Planes and helicopters");
        case VehicleGroup::Watercraft: return tr("vehicles.watercraft", "Boats");
        case VehicleGroup::Trailers: return tr("vehicles.trailers", "Trailers");
        default: return {};
    }
}

bool isLarge(int group) {
    switch (static_cast<VehicleGroup>(group)) {
        case VehicleGroup::Trucks: case VehicleGroup::Military: case VehicleGroup::Aircraft: case VehicleGroup::Watercraft: return true;
        default: return false;
    }
}

void tellVehicle(App& app, VehicleResult result, const std::string& done) {
    switch (result) {
        case VehicleResult::Done: return app.notices.push(NoticeKind::Done, done);
        case VehicleResult::NoPlayer: return app.notices.push(NoticeKind::Error, tr("game.no_player", "Wait until you are in control of your character."));
        case VehicleResult::Refused: return app.notices.push(NoticeKind::Error, tr("game.refused", "The game didn't create this model. The reason is in ViceHook.log."));
        case VehicleResult::NoVehicle: return app.notices.push(NoticeKind::Info, tr("vehicles.none", "There is no vehicle for that right now."));
        case VehicleResult::Occupied: return app.notices.push(NoticeKind::Error, tr("game.get_out", "Get out of the vehicle first."));
    }
}

void create(App& app, const VehicleModel& vehicle) {
    app.jobs.start([&app, vehicle] {
        log(std::string("vehicle: ") + vehicle.model);
        SpawnOptions options;
        options.inside = app.settings.spawnInside && vehicle.group != static_cast<int>(VehicleGroup::Trailers);
        options.replace = app.settings.spawnReplace;
        options.distance = isLarge(vehicle.group) ? 14.f : 6.f;
        tellVehicle(app, app.vehicles.create(modelKey(vehicle.model), options), fillIn(tr("vehicles.done", "{0} delivered."), vehicle.name));
    });
}

}  // namespace

void defineVehiclesPage(App& app) {
    app.menu.define("vehicles", {[] { return tr("vehicles.title", "Vehicles"); }, [&app](Page& page) {
        page.header(tr("vehicles.create", "Create a vehicle"));
        for (int group = 0; group < static_cast<int>(VehicleGroup::Count); group++) {
            int count = 0;
            for (const VehicleModel& vehicle : vehicleModels()) count += vehicle.group == group;
            page.link(groupName(group), fillIn(tr("vehicles.count", "Models to choose from: {0}."), std::to_string(count)), "vehicles." + std::to_string(group));
        }
        page.header(tr("vehicles.options", "When creating"));
        page.toggle(tr("vehicles.inside", "Start at the wheel"), tr("vehicles.inside.help", "Puts you in the driver's seat right away."),
                    [&app] { return app.settings.spawnInside; },
                    [&app](bool on) {
                        app.settings.spawnInside = on;
                        app.save("vm.spawn_inside", on ? "1" : "0");
                    });
        page.toggle(tr("vehicles.replace", "One at a time"), tr("vehicles.replace.help", "Removes the last vehicle you created when you ask for another."),
                    [&app] { return app.settings.spawnReplace; },
                    [&app](bool on) {
                        app.settings.spawnReplace = on;
                        app.save("vm.spawn_replace", on ? "1" : "0");
                    });
        page.header(tr("vehicles.current", "Your vehicle"));
        page.action(tr("vehicles.repair", "Repair and wash"), tr("vehicles.repair.help", "Works on the vehicle you are in, or on the last one you drove."), [&app] {
            app.jobs.start([&app] { tellVehicle(app, app.vehicles.repair(), tr("vehicles.repaired", "Good as new.")); });
        });
        page.action(tr("vehicles.remove", "Remove the last one created"), tr("vehicles.remove.help", "Only removes vehicles that came from this menu."), [&app] {
            app.jobs.start([&app] { tellVehicle(app, app.vehicles.removeLast(), tr("vehicles.removed", "Vehicle removed.")); });
        });
    }});
    for (int group = 0; group < static_cast<int>(VehicleGroup::Count); group++) {
        app.menu.define("vehicles." + std::to_string(group), {[group] { return groupName(group); }, [&app, group](Page& page) {
            for (const VehicleModel& vehicle : vehicleModels()) {
                if (vehicle.group != group) continue;
                std::string help = group == static_cast<int>(VehicleGroup::Watercraft)
                                       ? tr("vehicles.water.help", "Face the water: it appears a few metres in front of you.")
                                       : tr("vehicles.model.help", "It appears a few metres in front of you.");
                if (*vehicle.make) help = std::string(vehicle.make) + ". " + help;
                page.action(vehicle.name, help, [&app, vehicle] { create(app, vehicle); });
            }
        }});
    }
}

}  // namespace vicemenu
