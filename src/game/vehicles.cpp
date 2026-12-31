#include "game/vehicles.h"

#include "core/hook_extras.h"
#include "game/weapons.h"
#include "natives.h"

namespace vicemenu {

namespace {

constexpr int kDriver = -1;

bool exists(Entity entity) { return entity.valid() && ENTITY::DOES_ENTITY_EXIST(entity); }

void remove(Vehicle vehicle) {
    ENTITY::SET_ENTITY_AS_MISSION_ENTITY(vehicle, TRUE, TRUE);
    ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&vehicle));
}

}  // namespace

Vehicle vehicleOf(Ped ped) {
    return PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE, FALSE, FALSE) ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
}

Vehicle currentVehicle() {
    const Vehicle now = vehicleOf(PLAYER::PLAYER_PED_ID());
    if (exists(now)) return now;
    const Vehicle before = PLAYER::GET_PLAYERS_LAST_VEHICLE();
    return exists(before) ? before : Vehicle{};
}

void armourVehicle(Vehicle vehicle) {
    VEHICLE::SET_VEHICLE_TYRES_CAN_BURST(vehicle, FALSE);
    VEHICLE::SET_VEHICLE_STRONG(vehicle, TRUE);
    VEHICLE::SET_VEHICLE_HAS_STRONG_AXLES(vehicle, TRUE);
}

// O rastreador é uma peça do carro, como uma roda. Os nomes são do gta6-hash-database; o id de uma
// peça é o joaat do nome sem o "vehiclemod_" (conferido com rodas e nitro das tabelas do ViceHook).
void removeTrackers(Vehicle vehicle) {
    for (const char* name : {"basic_tracker", "advanced_tracker", "integrated_tracker", "military_tracker", "aircraft_tracker"}) {
        const uint32_t part = joaat(name);
        if (hookExtras().removeVehiclePart) hookExtras().removeVehiclePart(vehicle, part);
        else _UNNAMED::_0xBAF45734DD937C4E(vehicle, static_cast<int>(part));  // remover peça
    }
    VEHICLE::SET_VEHICLE_IS_STOLEN(vehicle, FALSE);
}

VehicleResult Vehicles::create(uint64_t model, const SpawnOptions& options) {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!exists(me) || ENTITY::IS_ENTITY_DEAD(me)) return VehicleResult::NoPlayer;
    const Vector3 place = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me, Vector3{0, options.distance, 0.5f});
    Vehicle made;
    if (!spawnVehicle(model, place, ENTITY::GET_ENTITY_HEADING(me), &made)) return VehicleResult::Refused;

    // A placa só muda antes de o jogo a desenhar.
    if (!options.plate.empty() && hookExtras().vehiclePlateSet) hookExtras().vehiclePlateSet(made, options.plate.c_str());

    const Ped now = PLAYER::PLAYER_PED_ID();  // criar leva alguns quadros
    if (options.inside && exists(now)) {
        PED::SET_PED_INTO_VEHICLE(now, made, kDriver);
        VEHICLE::SET_VEHICLE_ENGINE_ON(made, TRUE, TRUE, FALSE);
    }
    if (options.clean) {
        removeTrackers(made);
        toClean_ = made;
        cleanUntil_ = 0;
    }
    if (exists(last_)) {
        // O que fica é devolvido ao jogo, que o tira quando o jogador se afasta. Um script só pode ter 98 veículos.
        if (options.replace && vehicleOf(now) != last_) remove(last_);
        else ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(reinterpret_cast<Any>(&last_));
    }
    last_ = made;
    return VehicleResult::Done;
}

VehicleResult Vehicles::repair() {
    const Vehicle vehicle = currentVehicle();
    if (!exists(vehicle)) return VehicleResult::NoVehicle;
    VEHICLE::SET_VEHICLE_FIXED(vehicle);
    VEHICLE::SET_VEHICLE_DIRT_LEVEL(vehicle, 0);
    return VehicleResult::Done;
}

VehicleResult Vehicles::clean() {
    const Vehicle vehicle = currentVehicle();
    if (!exists(vehicle)) return VehicleResult::NoVehicle;
    removeTrackers(vehicle);
    return VehicleResult::Done;
}

VehicleResult Vehicles::flip() {
    const Vehicle vehicle = currentVehicle();
    if (!exists(vehicle)) return VehicleResult::NoVehicle;
    const Vector3 turned = ENTITY::GET_ENTITY_ROTATION(vehicle, 2);
    ENTITY::SET_ENTITY_ROTATION(vehicle, Vector3{0, 0, turned.z}, 2, TRUE);
    VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(vehicle, TRUE, 0, FALSE);
    return VehicleResult::Done;
}

VehicleResult Vehicles::boost() {
    const Vehicle vehicle = vehicleOf(PLAYER::PLAYER_PED_ID());
    if (!exists(vehicle)) return VehicleResult::NoVehicle;
    VEHICLE::SET_VEHICLE_FORWARD_SPEED(vehicle, ENTITY::GET_ENTITY_SPEED(vehicle) + 15, FALSE);
    return VehicleResult::Done;
}

void Vehicles::watch(double now) {
    if (!toClean_.valid()) return;
    if (cleanUntil_ == 0) cleanUntil_ = now + 3;
    if (exists(toClean_) && now < cleanUntil_) return removeTrackers(toClean_);
    toClean_ = {};
}

VehicleResult Vehicles::removeLast() {
    if (!exists(last_)) return VehicleResult::NoVehicle;
    if (vehicleOf(PLAYER::PLAYER_PED_ID()) == last_) return VehicleResult::Occupied;
    remove(last_);
    last_ = {};
    return VehicleResult::Done;
}

VehicleResult vehicleTrick(VehicleTrick trick) {
    const Vehicle vehicle = currentVehicle();
    if (!vehicle.valid()) return VehicleResult::NoVehicle;
    const Ped me = PLAYER::PLAYER_PED_ID();
    switch (trick) {
        case VehicleTrick::OpenDoors:
            for (int door = 0; door < VEHICLE::GET_NUMBER_OF_VEHICLE_DOORS(vehicle); door++) VEHICLE::SET_VEHICLE_DOOR_OPEN(vehicle, door, FALSE, FALSE);
            break;
        case VehicleTrick::ShutDoors: VEHICLE::SET_VEHICLE_DOORS_SHUT(vehicle, FALSE); break;
        case VehicleTrick::Lock: VEHICLE::SET_VEHICLE_DOORS_LOCKED(vehicle, 2); break;
        case VehicleTrick::Unlock: VEHICLE::SET_VEHICLE_DOORS_LOCKED(vehicle, 1); break;
        case VehicleTrick::SirenOn: VEHICLE::SET_VEHICLE_SIREN(vehicle, TRUE); break;
        case VehicleTrick::SirenOff: VEHICLE::SET_VEHICLE_SIREN(vehicle, FALSE); break;
        case VehicleTrick::EngineOn: VEHICLE::SET_VEHICLE_ENGINE_ON(vehicle, TRUE, TRUE, FALSE); break;
        case VehicleTrick::EngineOff: VEHICLE::SET_VEHICLE_ENGINE_ON(vehicle, FALSE, TRUE, TRUE); break;
        case VehicleTrick::FixTires:
            for (int wheel = 0; wheel < 10; wheel++) VEHICLE::SET_VEHICLE_TYRE_FIXED(vehicle, wheel);
            break;
        case VehicleTrick::Fuel: _UNNAMED::VI_SET_VEHICLE_FUEL_FRACTION(vehicle, 1.f); break;
        case VehicleTrick::Eject:
            if (vehicleOf(me) != vehicle) return VehicleResult::NoVehicle;
            PED::_WARP_PED_OUT_OF_VEHICLE(me);
            scriptWait(0);
            ENTITY::SET_ENTITY_VELOCITY(me, Vector3{0, 0, 25});
            break;
        case VehicleTrick::Explode:
            if (vehicleOf(me) == vehicle) return VehicleResult::Occupied;
            VEHICLE::EXPLODE_VEHICLE(vehicle, TRUE, FALSE, Entity{});
            break;
        case VehicleTrick::Delete: {
            if (vehicleOf(me) == vehicle) {
                PED::_WARP_PED_OUT_OF_VEHICLE(me);
                scriptWait(200);
            }
            if (vehicleOf(me) == vehicle) return VehicleResult::Occupied;
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(vehicle, TRUE, TRUE);
            alignas(16) Entity gone = vehicle;
            ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&gone));
            break;
        }
    }
    return VehicleResult::Done;
}

VehicleResult tuneVehicle(double speed, double grip, double brakes) {
    const Vehicle vehicle = currentVehicle();
    if (!vehicle.valid()) return VehicleResult::NoVehicle;
    const HookExtras& hook = hookExtras();
    if (!hook.vehicleHandlingReset || !hook.vehicleHandlingGet || !hook.vehicleHandlingSet) return VehicleResult::Refused;
    hook.vehicleHandlingReset(vehicle);
    bool good = true;
    const auto scale = [&](uint32_t field, double times) {
        float value = 0;
        if (times != 1) good = hook.vehicleHandlingGet(vehicle, field, &value) && hook.vehicleHandlingSet(vehicle, field, value * static_cast<float>(times)) && good;
    };
    scale(VH_HANDLING_TOP_SPEED, speed);
    scale(VH_HANDLING_GRIP, grip);
    scale(VH_HANDLING_BRAKE_FORCE, brakes);
    return good ? VehicleResult::Done : VehicleResult::Refused;
}

}  // namespace vicemenu
