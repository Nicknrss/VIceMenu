#include "game/teleport.h"

#include "game/vehicles.h"
#include "natives.h"

namespace vicemenu {

namespace {

bool exists(Entity entity) { return entity.valid() && ENTITY::DOES_ENTITY_EXIST(entity); }

Entity mover() {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!exists(me) || ENTITY::IS_ENTITY_DEAD(me)) return {};
    const Vehicle vehicle = vehicleOf(me);
    return exists(vehicle) ? vehicle : me;
}

void put(Entity entity, Vector3 at) { ENTITY::SET_ENTITY_COORDS(entity, at, FALSE, FALSE, FALSE, FALSE, -1.f); }

// Preso no ar enquanto o chão do lugar carrega.
bool waitForGround(Entity entity) {
    for (int i = 0; i < 50; i++) {
        scriptWait(100);
        if (!exists(entity)) return false;
        if (ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY(entity)) return true;
    }
    return false;
}

}  // namespace

std::optional<Place> Teleport::here() const {
    const Entity entity = mover();
    if (!entity.valid()) return {};
    const Vector3 at = ENTITY::GET_ENTITY_COORDS(entity, TRUE);
    return Place{0, at.x, at.y, at.z, ENTITY::GET_ENTITY_HEADING(entity)};
}

TeleportResult Teleport::to(const Place& place) {
    const Entity entity = mover();
    const auto from = here();
    if (!from) return TeleportResult::NoPlayer;
    ENTITY::FREEZE_ENTITY_POSITION(entity, TRUE);
    put(entity, {place.x, place.y, place.z});
    ENTITY::SET_ENTITY_HEADING(entity, place.heading);
    waitForGround(entity);  // o lugar foi salvo em pé: mesmo sem a resposta, a altura é boa
    ENTITY::FREEZE_ENTITY_POSITION(entity, FALSE);
    before_ = from;
    return TeleportResult::Done;
}

TeleportResult Teleport::toWaypoint() {
    if (!HUD::IS_WAYPOINT_ACTIVE()) return TeleportResult::NoWaypoint;
    const Vector3 to = MAP::_GET_WAYPOINT_COORDS();
    return toSpot(to.x, to.y);
}

TeleportResult Teleport::toSpot(float x, float y) {
    const Vector3 to{x, y, 0};
    const Entity entity = mover();
    const auto from = here();
    if (!from) return TeleportResult::NoPlayer;
    constexpr float kHigh = 300;
    ENTITY::FREEZE_ENTITY_POSITION(entity, TRUE);
    put(entity, {to.x, to.y, kHigh});
    bool found = false;
    float ground = 0;
    if (waitForGround(entity)) {
        alignas(16) float height[4] = {}, normal[8] = {};
        found = MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD({to.x, to.y, 1000.f}, reinterpret_cast<Any>(height), reinterpret_cast<Any>(normal)) != 0;
        ground = height[0];
        if (!found) {
            const float above = ENTITY::GET_ENTITY_HEIGHT_ABOVE_GROUND(entity, FALSE);
            found = above > 1 && above < kHigh * 2;
            ground = kHigh - above;
        }
    }
    if (exists(entity)) {
        put(entity, found ? Vector3{to.x, to.y, ground + 1} : Vector3{from->x, from->y, from->z});
        ENTITY::FREEZE_ENTITY_POSITION(entity, FALSE);
    }
    if (!found) return TeleportResult::NoGround;
    before_ = from;
    return TeleportResult::Done;
}

TeleportResult Teleport::back() {
    if (!before_) return TeleportResult::NoReturn;
    return to(Place(*before_));
}

TeleportResult Teleport::forward(float metres) {
    const Entity entity = mover();
    const auto from = here();
    if (!from) return TeleportResult::NoPlayer;
    put(entity, ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(entity, Vector3{0, metres, 0}));
    before_ = from;
    return TeleportResult::Done;
}

}  // namespace vicemenu
