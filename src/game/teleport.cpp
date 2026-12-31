// O método segue o do Bogdy Menu, de ByBogdy, feito a partir do Kerosene, de ACDevkit (MIT, ver
// third_party/bogdy-menu-LICENSE): alturas, tempos e a vigia depois da chegada são os dele, que funcionavam no jogo.
//
// O jogo só carrega o chão perto de onde o jogador está. Procurar a altura lá do alto não funciona: a resposta não vem,
// ou vem errada, e o jogador acaba debaixo da terra. Aqui ele espera preso perto do solo até a superfície aparecer.
#include "game/teleport.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/hook.h"
#include "game/vehicles.h"
#include "natives.h"

namespace vicemenu {

namespace {

constexpr float kSky = 1000;  // a busca desce daqui: acha a superfície mais alta, e um telhado conta
struct Wait { float height; ULONGLONG ms; };
constexpr Wait kWaits[] = {{40, 1400}, {140, 700}, {8, 700}, {280, 600}, {450, 600}, {650, 600}, {850, 600}};  // quase todo o mapa fica abaixo da primeira
constexpr ULONGLONG kSearchMost = 10000, kHoldMost = 3000;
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
    for (const float from : {ground + 3, std::max(ground, 0.f) + 40}) {
        alignas(16) float height[4] = {};
        if (WATER::GET_WATER_HEIGHT_NO_WAVES({x, y, from}, reinterpret_cast<Any>(height)) && std::isfinite(height[0]) &&
            height[0] > ground + 0.3f && height[0] < ground + 80 && height[0] > -20 && height[0] < 300)
            return height[0];
    }
    return {};
}

// Da superfície ao centro de quem chega
float standing(Entity entity) {
    if (ENTITY::IS_ENTITY_A_PED(entity)) return 1;
    alignas(16) float low[8] = {}, high[8] = {};  // com folga para o que o jogo escrever
    MISC::GET_MODEL_DIMENSIONS(ENTITY::GET_ENTITY_MODEL(entity), reinterpret_cast<Any>(low), reinterpret_cast<Any>(high));
    return low[2] < 0 && low[2] > -6 ? 0.3f - low[2] : 1.3f;
}

// Preso em `at` até o chão de lá carregar: o jogo avisa, ou a busca responde por 0,6 s seguidos.
// false: não carregou a tempo, ou quem esperava deixou de existir.
bool holdAt(Entity entity, Vector3 at, ULONGLONG least, ULONGLONG most) {
    ENTITY::FREEZE_ENTITY_POSITION(entity, TRUE);
    ULONGLONG answered = 0;
    for (const ULONGLONG start = GetTickCount64(); exists(entity);) {
        STREAMING::REQUEST_COLLISION_AT_COORD(at);
        put(entity, at);
        scriptWait(0);
        if (!exists(entity)) return false;
        const ULONGLONG now = GetTickCount64();
        if (!surfaceBelow(at.x, at.y, kSky)) answered = 0;
        else if (!answered) answered = now;
        const bool loaded = ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY(entity) || (answered && now - answered >= 600);
        if (now - start >= least && loaded) return true;
        if (now - start >= most) return false;
    }
    return false;
}

std::optional<float> findSurface(Entity entity, float x, float y, float hint) {
    std::vector<Wait> waits(std::begin(kWaits), std::end(kWaits));
    if (hint > 1) waits.insert(waits.begin(), {hint + 30, 700});
    ENTITY::FREEZE_ENTITY_POSITION(entity, TRUE);
    const ULONGLONG start = GetTickCount64();
    const auto late = [start] { return GetTickCount64() - start >= kSearchMost; };
    std::optional<float> found;
    for (size_t i = 0; !found && !late(); i++) {
        const Wait& wait = waits[i % waits.size()];
        const Vector3 at{x, y, wait.height};
        for (const ULONGLONG since = GetTickCount64(); !found && !late() && GetTickCount64() - since < wait.ms;) {
            if (!exists(entity)) return {};
            STREAMING::REQUEST_COLLISION_AT_COORD(at);
            if (wait.height > 60) STREAMING::REQUEST_COLLISION_AT_COORD({x, y, 20});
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
        STREAMING::REQUEST_COLLISION_AT_COORD({x, y, *found});
        put(entity, {x, y, *found + standing(entity)});
        scriptWait(0);
        if (!exists(entity)) return {};
        const auto again = surfaceBelow(x, y, kSky);
        const ULONGLONG now = GetTickCount64();
        if (again && std::fabs(*again - *found) > 0.3f) {
            found = again;
            same = now;
        }
        const bool loaded = ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY(entity) != FALSE;
        if ((now - same >= 200 && (loaded || now - settling >= 600)) || now - settling >= 1500) return found;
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
    holdAt(entity, at, 250, kHoldMost);  // o lugar foi salvo em pé: mesmo sem a resposta, a altura é boa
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
    const ULONGLONG start = GetTickCount64();
    const auto ground = findSurface(entity, x, y, hint);
    auto water = waterOver(x, y, ground.value_or(-30.f));
    if (!water && ground && *ground < -0.5f) water = 0.f;  // fundo do mar: a superfície é o nível zero
    const std::string spot = std::to_string(std::lround(x)) + ", " + std::to_string(std::lround(y));
    if (!exists(entity) || (!ground && !water)) {
        if (exists(entity)) holdAt(entity, {from->x, from->y, from->z}, 250, kHoldMost);
        release(entity);
        log("teleport: no ground at " + spot + ", back where you were");
        return TeleportResult::NoGround;
    }
    const Vector3 at{x, y, water ? *water + 0.5f : *ground + standing(entity)};
    log("teleport: " + spot + (ground ? ", ground " + std::to_string(*ground) : ", no ground") + (water ? ", water " + std::to_string(*water) : "") +
        ", put at " + std::to_string(at.z + above) + " after " + std::to_string(GetTickCount64() - start) + " ms");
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
    // Longe do ponto e com chão embaixo, ele pulou do prédio: não atravessou nada.
    if (now.z < guard_->floor) {
        const bool away = std::hypot(now.x - guard_->at.x, now.y - guard_->at.y) > 4;
        if (!away || !surfaceBelow(now.x, now.y, now.z + 1)) return true;
    }
    if (GetTickCount64() > guard_->until) guard_.reset();
    return false;
}

TeleportResult Teleport::rescue() {
    if (!guard_) return TeleportResult::Done;
    Guard now = *guard_;
    guard_.reset();
    const bool again = now.tries++ < kRescues;
    holdAt(now.entity, again ? now.at : Vector3{now.home.x, now.home.y, now.home.z}, 500, kHoldMost);
    release(now.entity);
    if (!again) return TeleportResult::NoGround;
    now.until = GetTickCount64() + kGuardMs;
    guard_ = now;
    return TeleportResult::Done;
}

}  // namespace vicemenu
