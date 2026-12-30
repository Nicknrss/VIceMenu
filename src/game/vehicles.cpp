#include "game/vehicles.h"

#include "natives.h"

namespace vicemenu {

namespace {

constexpr int kDriver = -1;

bool exists(Entity entity) { return entity.valid() && ENTITY::DOES_ENTITY_EXIST(entity); }

void remove(Vehicle vehicle) {
    ENTITY::SET_ENTITY_AS_MISSION_ENTITY(vehicle, TRUE, TRUE);
    ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&vehicle));
}

Vehicle using_(Ped ped) {
    return PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE, FALSE, FALSE) ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
}

}  // namespace

VehicleResult Vehicles::create(uint64_t model, const SpawnOptions& options) {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!exists(me) || ENTITY::IS_ENTITY_DEAD(me)) return VehicleResult::NoPlayer;
    const Vector3 place = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me, Vector3{0, options.distance, 0.5f});
    Vehicle made;
    if (!spawnVehicle(model, place, ENTITY::GET_ENTITY_HEADING(me), &made)) return VehicleResult::Refused;

    const Ped now = PLAYER::PLAYER_PED_ID();  // criar leva alguns quadros
    if (options.inside && exists(now)) {
        PED::SET_PED_INTO_VEHICLE(now, made, kDriver);
        VEHICLE::SET_VEHICLE_ENGINE_ON(made, TRUE, TRUE, FALSE);
    }
    if (exists(last_)) {
        // O que fica é devolvido ao jogo, que o tira quando o jogador se afasta. Um script só pode ter 98 veículos.
        if (options.replace && using_(now) != last_) remove(last_);
        else ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(reinterpret_cast<Any>(&last_));
    }
    last_ = made;
    return VehicleResult::Done;
}

VehicleResult Vehicles::repair() {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!exists(me)) return VehicleResult::NoPlayer;
    Vehicle vehicle = using_(me);
    if (!exists(vehicle)) vehicle = PLAYER::GET_PLAYERS_LAST_VEHICLE();
    if (!exists(vehicle)) return VehicleResult::NoVehicle;
    VEHICLE::SET_VEHICLE_FIXED(vehicle);
    VEHICLE::SET_VEHICLE_DIRT_LEVEL(vehicle, 0);
    return VehicleResult::Done;
}

VehicleResult Vehicles::removeLast() {
    if (!exists(last_)) return VehicleResult::NoVehicle;
    if (using_(PLAYER::PLAYER_PED_ID()) == last_) return VehicleResult::Occupied;
    remove(last_);
    last_ = {};
    return VehicleResult::Done;
}

}  // namespace vicemenu
