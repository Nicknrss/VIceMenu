#include "game/powers.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iterator>

#include "core/hook_extras.h"
#include "game/models.h"
#include "game/vehicles.h"
#include "game/weapons.h"
#include "natives.h"

namespace vicemenu {

namespace {

constexpr int kExplosion = 2;
constexpr int kForce = 1;  // um empurrão de uma vez
constexpr float kPi = 3.14159265f;

bool exists(Entity entity) { return entity.valid() && ENTITY::DOES_ENTITY_EXIST(entity); }
Vector3 add(Vector3 a, Vector3 b, float k = 1) { return Vector3{a.x + b.x * k, a.y + b.y * k, a.z + b.z * k}; }
Vector3 between(Vector3 from, Vector3 to) { return add(to, from, -1); }
float size(Vector3 v) { return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }
float random(float from, float to) { return from + (to - from) * static_cast<float>(rand()) / static_cast<float>(RAND_MAX); }

// Para onde a câmera olha. O jogo dá os ângulos em radianos.
Vector3 lookingAt() {
    const Vector3 r = CAM::GET_GAMEPLAY_CAM_ROT(2);
    const float flat = std::cos(r.x);
    return Vector3{-std::sin(r.z) * flat, std::cos(r.z) * flat, std::sin(r.x)};
}

struct Aim { bool hit; Vector3 at; Entity entity; };
Aim aim(float reach) {
    const Vector3 from = CAM::GET_GAMEPLAY_CAM_COORD(), to = add(from, lookingAt(), reach);
    VhRayHit hit{};
    if (!hookExtras().raycast || hookExtras().raycast(&from, &to, VH_RAY_ALL, PLAYER::PLAYER_PED_ID(), VH_RAY_THROUGH_GLASS, &hit) != 1) return {false, to, {}};
    return {true, hit.pos, hit.entity};
}

void push(Entity entity, Vector3 force) {
    ENTITY::APPLY_FORCE_TO_ENTITY_CENTER_OF_MASS(entity, kForce, force, FALSE, FALSE, TRUE, FALSE);
}

void erase(Entity entity) {
    if (!exists(entity)) return;
    ENTITY::SET_ENTITY_AS_MISSION_ENTITY(entity, TRUE, TRUE);
    alignas(16) Entity gone = entity;
    ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&gone));
}

bool held(int key) { return hookExtras().keyIsDown && hookExtras().keyIsDown(key); }

// Frente, lado e altura, do teclado ou do controle, de -1 a 1.
Vector3 steering() {
    Vector3 out{static_cast<float>(held('D') - held('A')), static_cast<float>(held('W') - held('S')), static_cast<float>(held(VK_SPACE) - held(VK_CONTROL))};
    VhPad pad{};
    if (hookExtras().getPadState && hookExtras().getPadState(&pad)) {
        const auto stick = [](SHORT value) { return std::abs(static_cast<int>(value)) < 8000 ? 0.f : value / 32767.f; };
        out.x += stick(pad.thumbLX);
        out.y += stick(pad.thumbLY);
        out.z += (pad.rightTrigger - pad.leftTrigger) / 255.f;
    }
    return out;
}

Vector3 steer(Vector3 from, float metres) {
    const Vector3 want = steering(), look = lookingAt();
    const float flat = std::max(std::sqrt(look.x * look.x + look.y * look.y), 0.001f);
    from = add(from, look, want.y * metres);
    from = add(from, Vector3{look.y / flat, -look.x / flat, 0}, want.x * metres);
    from.z += want.z * metres;
    return from;
}

template <class Do>
void eachNear(int kind, Vector3 place, float radius, Do act) {
    if (!hookExtras().worldGetNear) return;
    Entity found[64];
    const int count = std::min(hookExtras().worldGetNear(kind, &place, radius, found, 64), 64);
    const Ped me = PLAYER::PLAYER_PED_ID();
    for (int i = 0; i < count; i++)
        if (found[i] != me && found[i] != vehicleOf(me)) act(found[i]);
}

}  // namespace

void Powers::tick(const Cheats& want, double now, double dt, bool typing) {
    if (!exists(PLAYER::PLAYER_PED_ID())) return;
    gun(static_cast<GunMode>(want.gunMode), now, dt);
    camera(static_cast<CameraMode>(want.cameraMode), now, dt, typing);
    disaster(static_cast<Disaster>(want.disaster), now);
    if (want.gravity != gravity_) {
        gravity_ = want.gravity;
        if (gravity_ >= 9.8) {
            if (hookExtras().gravityReset) hookExtras().gravityReset(thisModule());
        } else if (hookExtras().gravitySet) hookExtras().gravitySet(thisModule(), static_cast<float>(gravity_));
    }
    if (want.nightVision != night_) _UNNAMED::SET_NIGHTVISION(night_ = want.nightVision);
    if (want.heatVision != heat_) GRAPHICS::SET_SEETHROUGH(heat_ = want.heatVision);
    tricks(want, now, typing);
    clear(now, false);
}

void Powers::keep(Entity entity, double until) { made_.push_back({entity, until}); }

void Powers::clear(double now, bool all) {
    for (size_t i = made_.size(); i-- > 0;) {
        if (!all && now < made_[i].until && exists(made_[i].entity)) continue;
        if (made_[i].entity != vehicleOf(PLAYER::PLAYER_PED_ID())) erase(made_[i].entity);
        made_.erase(made_.begin() + static_cast<std::ptrdiff_t>(i));
    }
}

void Powers::gun(GunMode mode, double now, double dt) {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (mode != GunMode::Lift) held_ = {};
    if (mode == GunMode::Normal) return;
    const bool shooting = PED::IS_PED_SHOOTING(me) != FALSE;

    // Telecinese: o que está na mira flutua à frente enquanto o jogador mira; atirar lança.
    if (mode == GunMode::Lift) {
        if (!PLAYER::IS_PLAYER_FREE_AIMING(PLAYER::GET_PLAYER_INDEX())) return void(held_ = Entity{});
        if (!exists(held_)) held_ = now >= nextShot_ ? aim(80).entity : Entity{};
        if (!exists(held_)) return;
        if (shooting) {
            ENTITY::SET_ENTITY_VELOCITY(held_, add(Vector3{}, lookingAt(), 60));
            held_ = {};
            nextShot_ = now + 0.6;
            return;
        }
        const Vector3 goal = add(CAM::GET_GAMEPLAY_CAM_COORD(), lookingAt(), 9);
        const Vector3 way = between(ENTITY::GET_ENTITY_COORDS(held_, FALSE), goal);
        const float speed = std::min(size(way) * 6, 40.f);
        ENTITY::SET_ENTITY_VELOCITY(held_, size(way) > 0.05f ? add(Vector3{}, way, speed / size(way)) : Vector3{});
        return;
    }
    (void)dt;
    if (!shooting || now < nextShot_) return;
    nextShot_ = now + (mode == GunMode::Vehicle ? 0.6 : 0.08);
    const Aim target = aim(300);
    const Vector3 look = lookingAt();
    const bool thing = exists(target.entity) && target.entity != vehicleOf(me);
    switch (mode) {
        case GunMode::Explosive:
            if (target.hit) FIRE::ADD_EXPLOSION(target.at, kExplosion, 1.f, TRUE, FALSE, 1.f);
            break;
        case GunMode::Push:
            if (thing) push(target.entity, add(Vector3{0, 0, 15}, look, ENTITY::IS_ENTITY_A_VEHICLE(target.entity) ? 240.f : 60.f));
            break;
        case GunMode::Freeze:
            if (thing) ENTITY::FREEZE_ENTITY_POSITION(target.entity, TRUE);
            break;
        case GunMode::Fire:
            if (thing) FIRE::START_ENTITY_FIRE(target.entity, 1.f, 0, 0);
            else if (target.hit) FIRE::START_SCRIPT_FIRE(target.at, 1.f, 0, 1.f, 0);
            break;
        case GunMode::Delete:
            if (thing) erase(target.entity);
            break;
        case GunMode::TeleportTo:
            if (target.hit) ENTITY::SET_ENTITY_COORDS_NO_OFFSET(me, add(target.at, Vector3{-look.x, -look.y, 1.f}), FALSE, FALSE, FALSE, 0);
            break;
        case GunMode::Vehicle: {
            Vehicle made;
            if (made_.size() < 20 && spawnVehicle(modelKey("sultan"), add(CAM::GET_GAMEPLAY_CAM_COORD(), look, 9), ENTITY::GET_ENTITY_HEADING(me), &made)) {
                ENTITY::SET_ENTITY_VELOCITY(made, add(Vector3{}, look, 50));
                keep(made, now + 25);
            }
            break;
        }
        case GunMode::Money:
            if (thing && ENTITY::IS_ENTITY_A_PED(target.entity) && hookExtras().moneyAdd) hookExtras().moneyAdd(0, 100);
            break;
        default: break;
    }
}

void Powers::leaveCamera(CameraMode mode) {
    if (mode == CameraMode::FirstPerson && hookExtras().cameraViewModeSet) hookExtras().cameraViewModeSet(-1);
    if (mode == CameraMode::Fly && exists(flying_)) {
        ENTITY::FREEZE_ENTITY_POSITION(flying_, FALSE);
        ENTITY::SET_ENTITY_COLLISION(flying_, TRUE, TRUE, FALSE);
    }
    if (mode == CameraMode::Free) ENTITY::FREEZE_ENTITY_POSITION(PLAYER::PLAYER_PED_ID(), FALSE);
    if (camera_) {
        CAM::RENDER_SCRIPT_CAMS(FALSE, FALSE, 0, TRUE, FALSE, 0);
        CAM::DESTROY_CAM(camera_, FALSE);
        camera_ = 0;
    }
    flying_ = {};
}

void Powers::camera(CameraMode mode, double now, double dt, bool typing) {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (mode != cameraMode_) {
        leaveCamera(cameraMode_);
        cameraMode_ = mode;
        cutAt_ = 0;
        if (mode == CameraMode::FirstPerson && hookExtras().cameraViewModeSet) hookExtras().cameraViewModeSet(2);
        if (mode == CameraMode::Free || mode == CameraMode::Cinema) {
            cameraAt_ = CAM::GET_GAMEPLAY_CAM_COORD();
            camera_ = CAM::CREATE_CAMERA_WITH_PARAMS(joaat("default_scripted_camera"), cameraAt_, CAM::GET_GAMEPLAY_CAM_ROT(2), 50.f, TRUE, 2);
            CAM::RENDER_SCRIPT_CAMS(TRUE, FALSE, 0, TRUE, FALSE, 0);
        }
        if (mode == CameraMode::Free) ENTITY::FREEZE_ENTITY_POSITION(me, TRUE);
    }
    const float metres = (held(VK_SHIFT) ? 60.f : 15.f) * static_cast<float>(dt);
    if (mode == CameraMode::Fly) {
        const Vehicle vehicle = vehicleOf(me);
        const Entity mover = vehicle.valid() ? vehicle : me;
        if (mover != flying_ && exists(flying_)) {
            ENTITY::FREEZE_ENTITY_POSITION(flying_, FALSE);
            ENTITY::SET_ENTITY_COLLISION(flying_, TRUE, TRUE, FALSE);
        }
        flying_ = mover;
        ENTITY::FREEZE_ENTITY_POSITION(mover, TRUE);
        ENTITY::SET_ENTITY_COLLISION(mover, FALSE, FALSE, FALSE);
        if (!typing) ENTITY::SET_ENTITY_COORDS_NO_OFFSET(mover, steer(ENTITY::GET_ENTITY_COORDS(mover, FALSE), metres), FALSE, FALSE, FALSE, 0);
    } else if (mode == CameraMode::Free && camera_) {
        if (!typing) cameraAt_ = steer(cameraAt_, metres);
        CAM::SET_CAM_COORD(camera_, cameraAt_, FALSE);
        CAM::SET_CAM_ROT(camera_, CAM::GET_GAMEPLAY_CAM_ROT(2), 2, FALSE);
    } else if (mode == CameraMode::Cinema && camera_ && now >= cutAt_) {
        // A cada poucos segundos, outro ponto em volta do jogador.
        cutAt_ = now + 6;
        const float turn = random(0, 2 * kPi), away = random(5, 12);
        CAM::SET_CAM_COORD(camera_, add(ENTITY::GET_ENTITY_COORDS(me, FALSE), Vector3{std::cos(turn) * away, std::sin(turn) * away, random(1, 5)}), FALSE);
        CAM::POINT_CAM_AT_ENTITY(camera_, me, Vector3{}, TRUE);
    }
}

void Powers::disaster(Disaster kind, double now) {
    const Vector3 me = ENTITY::GET_ENTITY_COORDS(PLAYER::PLAYER_PED_ID(), FALSE);
    if (kind != disaster_) {
        if (disaster_ == Disaster::Earthquake) CAM::STOP_GAMEPLAY_CAM_SHAKING(TRUE);
        if (disaster_ == Disaster::Zombies || disaster_ == Disaster::CarRain) clear(now, true);
        zombies_.clear();
        disaster_ = kind;
        nextEvent_ = 0;
        const Vector3 look = lookingAt();
        centre_ = add(me, Vector3{look.x, look.y, 0}, 35);
        if (kind == Disaster::Earthquake) CAM::SHAKE_GAMEPLAY_CAM(static_cast<int>(joaat("small_explosion_shake")), 0.6f);
    }
    if (kind == Disaster::None || now < nextEvent_) return;
    const auto somewhere = [&](float from, float to, float up) {
        const float turn = random(0, 2 * kPi), away = random(from, to);
        return add(me, Vector3{std::cos(turn) * away, std::sin(turn) * away, up});
    };
    const auto pullAll = [&](auto force) {
        for (const int type : {VH_WORLD_VEHICLES, VH_WORLD_PEDS}) eachNear(type, centre_, 60, force);
    };
    switch (kind) {
        case Disaster::Meteors:
            nextEvent_ = now + 0.7;
            FIRE::ADD_EXPLOSION(somewhere(15, 60, 0), kExplosion, 1.f, TRUE, FALSE, 1.f);
            break;
        case Disaster::Tornado: {
            nextEvent_ = now + 0.05;
            centre_ = add(centre_, Vector3{random(-0.6f, 0.6f), random(-0.6f, 0.6f), 0});
            pullAll([&](Entity entity) {
                const Vector3 way = between(ENTITY::GET_ENTITY_COORDS(entity, FALSE), centre_);
                const float reach = std::max(std::sqrt(way.x * way.x + way.y * way.y), 1.f);
                ENTITY::SET_ENTITY_VELOCITY(entity, Vector3{(-way.y * 14 + way.x * 5) / reach, (way.x * 14 + way.y * 5) / reach, 9});
            });
            break;
        }
        case Disaster::BlackHole:
            nextEvent_ = now + 0.05;
            pullAll([&](Entity entity) {
                const Vector3 way = between(ENTITY::GET_ENTITY_COORDS(entity, FALSE), add(centre_, Vector3{0, 0, 15}));
                if (size(way) < 4) return erase(entity);
                ENTITY::SET_ENTITY_VELOCITY(entity, add(Vector3{}, way, 18 / size(way)));
            });
            break;
        case Disaster::Earthquake:
            nextEvent_ = now + 0.4;
            CAM::SHAKE_GAMEPLAY_CAM(static_cast<int>(joaat("small_explosion_shake")), 0.6f);
            eachNear(VH_WORLD_VEHICLES, me, 60, [](Entity entity) { push(entity, Vector3{random(-30, 30), random(-30, 30), random(20, 60)}); });
            break;
        case Disaster::CarRain: {
            nextEvent_ = now + 1.2;
            constexpr const char* kCars[] = {"buffalo", "banshee", "sultan", "bison"};
            Vehicle made;
            if (made_.size() < 20 && spawnVehicle(modelKey(kCars[rand() % std::size(kCars)]), somewhere(8, 35, 40), random(0, 2 * kPi), &made)) keep(made, now + 25);
            break;
        }
        case Disaster::Zombies: {
            nextEvent_ = now + 2;
            zombies_.erase(std::remove_if(zombies_.begin(), zombies_.end(), [](Ped z) { return !exists(z) || ENTITY::IS_ENTITY_DEAD(z); }), zombies_.end());
            const auto people = streetPeople();
            Ped made;
            if (zombies_.size() < 12 && spawnPed(modelKey(people[static_cast<size_t>(rand()) % people.size()]), somewhere(18, 35, 0), 0, &made)) {
                ENTITY::SET_ENTITY_VISIBLE(made, TRUE);
                PED::SET_PED_KEEP_TASK(made, TRUE);
                TASK::TASK_COMBAT_PED(made, PLAYER::PLAYER_PED_ID(), 0, 16, 0, 0);
                zombies_.push_back(made);
                keep(made, now + 120);
            }
            break;
        }
        case Disaster::Riot:
        case Disaster::Panic: {
            nextEvent_ = now + 3;
            std::vector<Ped> crowd;
            eachNear(VH_WORLD_PEDS, me, 60, [&](Entity ped) {
                if (!ENTITY::IS_ENTITY_DEAD(ped)) crowd.push_back(ped);
            });
            for (size_t i = 0; i < crowd.size(); i++) {
                if (kind == Disaster::Panic) TASK::TASK_FLEE_PED(crowd[i], PLAYER::PLAYER_PED_ID(), 0, 0);
                else if (crowd.size() > 1 && !PED::IS_PED_IN_COMBAT(crowd[i], Entity{})) TASK::TASK_COMBAT_PED(crowd[i], crowd[(i + 1) % crowd.size()], 0, 16, 0, 0);
            }
            break;
        }
        case Disaster::PeopleRain: {
            nextEvent_ = now + 1;
            const auto people = streetPeople();
            Ped made;
            if (made_.size() < 20 && spawnPed(modelKey(people[static_cast<size_t>(rand()) % people.size()]), somewhere(5, 20, 25), 0, &made)) {
                ENTITY::SET_ENTITY_VISIBLE(made, TRUE);
                keep(made, now + 25);
            }
            break;
        }
        default: break;
    }
}

void Powers::tricks(const Cheats& want, double now, bool typing) {
    const Ped me = PLAYER::PLAYER_PED_ID();
    const Vehicle vehicle = vehicleOf(me);
    const Vector3 place = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    const auto shove = [&](float radius, float strength) {
        for (const int kind : {VH_WORLD_PEDS, VH_WORLD_VEHICLES})
            eachNear(kind, place, radius, [&](Entity entity) {
                const Vector3 way = between(place, ENTITY::GET_ENTITY_COORDS(entity, FALSE));
                push(entity, add(Vector3{0, 0, strength / 3}, way, strength / std::max(size(way), 1.f) * (kind == VH_WORLD_VEHICLES ? 4.f : 1.f)));
            });
    };
    if (want.oneHit || want.superPunch) {
        // Um golpe acertou quando a vida do adversário caiu.
        const Ped rival = PED::IS_PED_IN_MELEE_COMBAT(me) ? PED::GET_MELEE_TARGET_FOR_PED(me) : Ped{};
        const int health = exists(rival) ? ENTITY::GET_ENTITY_HEALTH(rival) : 0;
        if (exists(rival) && rival == rival_ && health < rivalHealth_) {
            if (want.superPunch) push(rival, add(Vector3{0, 0, 25}, lookingAt(), 90));
            if (want.oneHit) ENTITY::SET_ENTITY_HEALTH(rival, 0, me, FALSE, FALSE);
        }
        rival_ = rival;
        rivalHealth_ = health;
        if (want.oneHit && PED::IS_PED_SHOOTING(me)) {
            const Aim target = aim(300);
            if (exists(target.entity) && ENTITY::IS_ENTITY_A_PED(target.entity)) ENTITY::SET_ENTITY_HEALTH(target.entity, 0, me, FALSE, FALSE);
        }
    }
    if (exists(me) && (want.maxHealth > 1 || sturdy_.valid())) {
        // Outra pessoa, outra vida de origem. Subir enche; descer não deixa acima do normal.
        const bool changed = sturdy_ != me;
        if (changed) ownHealth_ = ENTITY::GET_ENTITY_MAX_HEALTH(me, FALSE);
        const int most = static_cast<int>(ownHealth_ * want.maxHealth);
        if (ownHealth_ > 0 && ENTITY::GET_ENTITY_MAX_HEALTH(me, FALSE) != most) {
            PED::SET_PED_MAX_HEALTH(me, most);
            if (!ENTITY::IS_ENTITY_DEAD(me)) ENTITY::SET_ENTITY_HEALTH(me, most, Entity{}, FALSE, FALSE);
        }
        sturdy_ = want.maxHealth > 1 ? me : Ped{};
    }
    if (want.forceField && now >= fieldAt_) {
        fieldAt_ = now + 0.15;
        shove(8, 25);
    }
    if (want.groundSlam) {
        if (ENTITY::IS_ENTITY_IN_AIR(me) && !vehicle.valid()) {
            if (airSince_ == 0) airSince_ = now;
        } else {
            if (airSince_ > 0 && now - airSince_ > 0.5 && !vehicle.valid()) {
                shove(12, 60);
                CAM::SHAKE_GAMEPLAY_CAM(static_cast<int>(joaat("small_explosion_shake")), 0.4f);
            }
            airSince_ = 0;
        }
    }
    if (want.perfectAim != aimSet_ && hookExtras().weaponStatSet && hookExtras().weaponStatClear) {
        aimSet_ = want.perfectAim;
        if (!aimSet_) hookExtras().weaponStatClear(0, nullptr);
        else
            for (const WeaponModel& weapon : weaponModels())
                for (const char* stat : {"accuracy_spread", "recoil_accuracy_max"}) hookExtras().weaponStatSet(weaponKey(weapon), stat, 0);
    }
    if (want.fewerCops != copsOff_) PED::SET_CREATE_RANDOM_COPS(!(copsOff_ = want.fewerCops));
    if (want.wind != wind_) MISC::SET_WIND_SPEED(static_cast<float>(wind_ = want.wind));
    if (want.vehicleJump && vehicle.valid() && !typing && now >= hopAt_ && held('J')) {
        hopAt_ = now + 0.8;
        const Vector3 ahead = ENTITY::GET_ENTITY_FORWARD_VECTOR(vehicle);
        ENTITY::SET_ENTITY_VELOCITY(vehicle, add(Vector3{0, 0, 8}, ahead, ENTITY::GET_ENTITY_SPEED(vehicle)));
    }
    if (now < slowAt_) return;
    slowAt_ = now + 2;
    if (want.endlessFuel && vehicle.valid()) _UNNAMED::VI_SET_VEHICLE_FUEL_FRACTION(vehicle, 1.f);
    const auto hold = [](bool locked, int64_t& kept, Account account) {
        if (!hookExtras().moneyGet || !hookExtras().moneyAdd) return;
        const int64_t amount = locked ? hookExtras().moneyGet(static_cast<int>(account)) : -1;
        if (!locked) kept = -1;
        else if (kept < 0) kept = amount;
        else if (amount >= 0 && amount != kept) hookExtras().moneyAdd(static_cast<int>(account), kept - amount);
    };
    hold(want.walletLocked, wallet_, Account::Wallet);
    hold(want.bankLocked, bank_, Account::Bank);
}

}  // namespace vicemenu
