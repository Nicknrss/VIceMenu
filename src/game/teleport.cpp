// O jogo só carrega o chão perto de onde o jogador está. Procurar a altura lá do alto não funciona: a resposta não vem,
// ou vem errada, e o jogador acaba debaixo da terra. Aqui ele espera preso perto do solo até a superfície aparecer.
#include "game/teleport.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "game/vehicles.h"
#include "natives.h"

namespace vicemenu {

namespace {

constexpr float kSky = 1000;  // a busca desce daqui: acha a superfície mais alta, e um telhado conta
constexpr float kWaits[] = {50, 150, 10, 300, 500, 750};  // alturas em que se espera, da mais comum em Leonida às serras
constexpr ULONGLONG kWaitEach = 1000, kSearchMost = 12000;
constexpr ULONGLONG kGuardMs = 2500;
constexpr int kRescues = 2;

bool exists(Entity entity) { return entity.valid() && ENTITY::DOES_ENTITY_EXIST(entity); }

Entity mover() {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!exists(me) || ENTITY::IS_ENTITY_DEAD(me)) return {};
    const Vehicle vehicle = vehicleOf(me);
    return exists(vehicle) ? vehicle : me;
}

void put(Entity entity, Vector3 at) { ENTITY::SET_ENTITY_COORDS(entity, at, FALSE, FALSE, FALSE, FALSE, -1.f); }

void release(Entity entity) {
    if (!exists(entity)) return;
    ENTITY::FREEZE_ENTITY_POSITION(entity, FALSE);
    ENTITY::SET_ENTITY_VELOCITY(entity, Vector3{0, 0, 0});
}

// A primeira superfície sólida abaixo de `from`
std::optional<float> surfaceBelow(float x, float y, float from) {
    alignas(16) float height[4] = {}, normal[8] = {};
    if (!MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD({x, y, from}, reinterpret_cast<Any>(height), reinterpret_cast<Any>(normal))) return {};
    if (!std::isfinite(height[0])) return {};
    return height[0];
}

std::optional<float> waterOver(float x, float y, float ground) {
    for (const float from : {ground + 2, std::max(ground, 0.f) + 50}) {
        alignas(16) float height[4] = {};
        if (WATER::GET_WATER_HEIGHT_NO_WAVES({x, y, from}, reinterpret_cast<Any>(height)) && std::isfinite(height[0]) &&
            height[0] > ground + 0.3f && height[0] < ground + 100)
            return height[0];
    }
    return {};
}

// Da superfície ao centro de quem chega
float standing(Entity entity) {
    if (ENTITY::IS_ENTITY_A_PED(entity)) return 1;
    alignas(16) float low[4] = {}, high[4] = {};
    MISC::GET_MODEL_DIMENSIONS(ENTITY::GET_ENTITY_MODEL(entity), reinterpret_cast<Any>(low), reinterpret_cast<Any>(high));
    return low[2] < -0.1f && low[2] > -15 ? 0.3f - low[2] : 1.f;
}

// Preso em `at` até o chão de lá carregar. false: não carregou a tempo, ou quem esperava deixou de existir.
bool holdAt(Entity entity, Vector3 at, ULONGLONG least, ULONGLONG most) {
    ENTITY::FREEZE_ENTITY_POSITION(entity, TRUE);
    for (const ULONGLONG start = GetTickCount64(); exists(entity);) {
        STREAMING::REQUEST_COLLISION_AT_COORD(at);
        put(entity, at);
        scriptWait(0);
        const ULONGLONG passed = GetTickCount64() - start;
        if (passed >= least && exists(entity) && ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY(entity)) return true;
        if (passed >= most) return false;
    }
    return false;
}

std::optional<float> findSurface(Entity entity, float x, float y, float hint) {
    std::vector<float> waits(std::begin(kWaits), std::end(kWaits));
    if (hint > 1) waits.insert(waits.begin(), hint + 20);
    ENTITY::FREEZE_ENTITY_POSITION(entity, TRUE);
    const ULONGLONG start = GetTickCount64();
    std::optional<float> found;
    for (size_t i = 0; !found && GetTickCount64() - start < kSearchMost; i++) {
        const Vector3 at{x, y, waits[i % waits.size()]};
        for (const ULONGLONG since = GetTickCount64(); !found && GetTickCount64() - since < kWaitEach;) {
            if (!exists(entity)) return {};
            STREAMING::REQUEST_COLLISION_AT_COORD(at);
            put(entity, at);
            scriptWait(0);
            found = surfaceBelow(x, y, kSky);
        }
    }
    if (!found) return {};
    // Um prédio ou o alto de um morro pode aparecer depois da rua: espera a resposta parar de mudar.
    const ULONGLONG settling = GetTickCount64();
    for (ULONGLONG same = settling;;) {
        if (!exists(entity)) return {};
        const Vector3 at{x, y, *found + standing(entity)};
        STREAMING::REQUEST_COLLISION_AT_COORD(at);
        put(entity, at);
        scriptWait(0);
        const auto again = surfaceBelow(x, y, kSky);
        const ULONGLONG now = GetTickCount64();
        if (again && std::fabs(*again - *found) > 0.25f) {
            found = again;
            same = now;
        }
        const bool loaded = exists(entity) && ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY(entity);
        if (now - same >= (loaded ? 250u : 800u) || now - settling >= 3000) return found;
    }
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
    guard_.reset();
    const Vector3 at{place.x, place.y, place.z};
    ENTITY::SET_ENTITY_HEADING(entity, place.heading);
    holdAt(entity, at, 250, 5000);  // o lugar foi salvo em pé: mesmo sem a resposta, a altura é boa
    release(entity);
    guard(entity, at, at.z - 8, *from);
    before_ = from;
    return TeleportResult::Done;
}

TeleportResult Teleport::toWaypoint() {
    if (!HUD::IS_WAYPOINT_ACTIVE()) return TeleportResult::NoWaypoint;
    const Vector3 to = MAP::_GET_WAYPOINT_COORDS();
    return toSpot(to.x, to.y, to.z);
}

TeleportResult Teleport::toSpot(float x, float y, float hint) {
    const Entity entity = mover();
    const auto from = here();
    if (!from) return TeleportResult::NoPlayer;
    guard_.reset();
    const auto ground = findSurface(entity, x, y, hint);
    auto water = waterOver(x, y, ground.value_or(-30.f));
    if (!water && ground && *ground < -0.5f) water = 0.f;  // fundo do mar: a superfície é o nível zero
    if (!exists(entity) || (!ground && !water)) {
        if (exists(entity)) holdAt(entity, {from->x, from->y, from->z}, 250, 5000);
        release(entity);
        return TeleportResult::NoGround;
    }
    const Vector3 at{x, y, water ? *water + 0.5f : *ground + standing(entity)};
    put(entity, {x, y, at.z + above});
    release(entity);
    guard(entity, at, (water ? std::min(ground.value_or(-30.f), *water) - 10 : *ground - 4), *from);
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
    guard_.reset();
    Vector3 at = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(entity, Vector3{0, metres, 0});
    // Numa ladeira, a mesma altura fica dentro do morro. Sem nada sólido embaixo, vai para a superfície.
    if (!surfaceBelow(at.x, at.y, at.z + 1.5f))
        if (const auto top = surfaceBelow(at.x, at.y, kSky); top && *top > at.z) at.z = *top + standing(entity);
    put(entity, at);
    before_ = from;
    return TeleportResult::Done;
}

void Teleport::guard(Entity entity, Vector3 at, float floor, const Place& home) {
    const auto falling = static_cast<ULONGLONG>(std::sqrt(above / 4.9f) * 1000);
    guard_ = Guard{entity, at, floor, home, GetTickCount64() + kGuardMs + falling, 0};
}

bool Teleport::fell() {
    if (!guard_) return false;
    if (!exists(guard_->entity) || mover().a != guard_->entity.a) return guard_.reset(), false;
    const Vector3 now = ENTITY::GET_ENTITY_COORDS(guard_->entity, TRUE);
    // Longe do ponto, ele andou ou pulou do prédio: não atravessou nada.
    if (std::hypot(now.x - guard_->at.x, now.y - guard_->at.y) > 4) return guard_.reset(), false;
    if (now.z < guard_->floor) return true;
    if (GetTickCount64() > guard_->until) guard_.reset();
    return false;
}

TeleportResult Teleport::rescue() {
    if (!guard_) return TeleportResult::Done;
    Guard now = *guard_;
    guard_.reset();
    const bool again = now.tries++ < kRescues;
    holdAt(now.entity, again ? now.at : Vector3{now.home.x, now.home.y, now.home.z}, 500, 5000);
    release(now.entity);
    if (!again) return TeleportResult::NoGround;
    now.until = GetTickCount64() + kGuardMs;
    guard_ = now;
    return TeleportResult::Done;
}

}  // namespace vicemenu
