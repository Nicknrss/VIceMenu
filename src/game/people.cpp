#include "game/people.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "core/hook_extras.h"
#include "game/looks.h"
#include "game/vehicles.h"
#include "game/weapons.h"
#include "natives.h"

namespace vicemenu {

namespace {

constexpr size_t kMostGuards = 7, kMostOthers = 40, kMostObjects = 100;
constexpr int kDriveLikeTraffic = 0x104087;  // o estilo que o jogo mais usa para o trânsito dele

bool exists(Entity entity) { return entity.valid() && ENTITY::DOES_ENTITY_EXIST(entity); }
bool ready(Ped ped) { return exists(ped) && !ENTITY::IS_ENTITY_DEAD(ped); }

void erase(Entity entity) {
    if (!exists(entity)) return;
    ENTITY::SET_ENTITY_AS_MISSION_ENTITY(entity, TRUE, TRUE);
    alignas(16) Entity gone = entity;
    ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&gone));
}

Entity playerGroup() {
    const Ped me = PLAYER::PLAYER_PED_ID();
    Entity group = PED::GET_PED_GROUP_INDEX(me);
    if (!group.valid()) {
        group = PED::CREATE_GROUP(0);
        PED::SET_PED_AS_GROUP_LEADER(me, group, TRUE);
        PED::SET_GROUP_SEPARATION_RANGE(group, 999.f);
    }
    return group;
}

float distance(Entity a, Entity b) {
    const Vector3 p = ENTITY::GET_ENTITY_COORDS(a, FALSE), q = ENTITY::GET_ENTITY_COORDS(b, FALSE);
    return std::sqrt((p.x - q.x) * (p.x - q.x) + (p.y - q.y) * (p.y - q.y) + (p.z - q.z) * (p.z - q.z));
}

// A pessoa viva mais perto do jogador que não está na lista.
Ped nearest(const std::vector<Ped>& known) {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!hookExtras().worldGetNear) return {};
    Entity found[64];
    const Vector3 place = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    const int count = std::min(hookExtras().worldGetNear(VH_WORLD_PEDS, &place, 40.f, found, 64), 64);
    for (int i = 0; i < count; i++)
        if (found[i] != me && ready(found[i]) && std::find(known.begin(), known.end(), found[i]) == known.end()) return found[i];
    return {};
}

Vector3 ahead(float right, float forward, float up) {
    return ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(PLAYER::PLAYER_PED_ID(), Vector3{right, forward, up});
}

}  // namespace

void People::forgetGone() {
    const auto gone = [](Ped ped) { return !ready(ped); };
    guards_.erase(std::remove_if(guards_.begin(), guards_.end(), gone), guards_.end());
    others_.erase(std::remove_if(others_.begin(), others_.end(), gone), others_.end());
    objects_.erase(std::remove_if(objects_.begin(), objects_.end(), [](Object o) { return !exists(o); }), objects_.end());
}

PeopleResult People::enlist(Ped ped, uint32_t weapon) {
    const Ped me = PLAYER::PLAYER_PED_ID();
    ENTITY::SET_ENTITY_AS_MISSION_ENTITY(ped, TRUE, TRUE);
    PED::SET_PED_AS_GROUP_MEMBER(ped, playerGroup());
    PED::SET_PED_RELATIONSHIP_GROUP_HASH(ped, PED::GET_PED_RELATIONSHIP_GROUP_HASH(me));
    PED::SET_PED_COMBAT_ABILITY(ped, 2);
    PED::SET_PED_ACCURACY(ped, 60);
    PED::SET_PED_KEEP_TASK(ped, TRUE);
    if (weapon && hookExtras().giveWeapon) hookExtras().giveWeapon(ped, weapon);
    guards_.push_back(ped);
    return PeopleResult::Done;
}

PeopleResult People::create(uint64_t model, bool guard, uint32_t weapon) {
    forgetGone();
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!ready(me)) return PeopleResult::NoPlayer;
    if (guard ? guards_.size() >= kMostGuards : others_.size() >= kMostOthers) return PeopleResult::Full;
    Ped made;
    const Vector3 place = guard ? ahead(1.5f, -2.f, 0.f) : ahead(0.f, 4.f, 0.f);
    if (!spawnPed(model, place, ENTITY::GET_ENTITY_HEADING(me), &made)) return PeopleResult::Refused;
    ENTITY::SET_ENTITY_VISIBLE(made, TRUE);  // o jogo cria pessoas escondidas
    if (guard) return enlist(made, weapon);
    if (weapon && hookExtras().giveWeapon) hookExtras().giveWeapon(made, weapon);
    others_.push_back(made);
    return PeopleResult::Done;
}

PeopleResult People::recruitNearest() {
    forgetGone();
    if (guards_.size() >= kMostGuards) return PeopleResult::Full;
    const Ped found = nearest(guards_);
    return found.valid() ? enlist(found, joaat("weaponspec_pistol_service_default")) : PeopleResult::Nobody;
}

PeopleResult People::order(Order order) {
    forgetGone();
    running_.clear();
    const Ped me = PLAYER::PLAYER_PED_ID();
    const bool toGuards = order == Order::Follow || order == Order::Stay || order == Order::Attack;
    const std::vector<Ped>& list = toGuards ? guards_ : others_;
    if (list.empty()) return PeopleResult::Nobody;
    alignas(16) Ped target{};
    if (order == Order::Attack) {
        PLAYER::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(PLAYER::GET_PLAYER_INDEX(), reinterpret_cast<Any>(&target));
        if (!target.valid() || !ENTITY::IS_ENTITY_A_PED(target)) return PeopleResult::NoPlayer;
        attackUntil_ = nextLook_ + 15;
    }
    if (toGuards) staying_ = order == Order::Stay;
    for (size_t i = 0; i < list.size(); i++) {
        const Ped ped = list[i];
        if (order != Order::Attack) TASK::CLEAR_PED_TASKS(ped, TRUE, FALSE);
        switch (order) {
            case Order::Follow: PED::SET_PED_AS_GROUP_MEMBER(ped, playerGroup()); break;
            case Order::Stay: TASK::TASK_STAND_STILL(ped, -1); break;
            case Order::Attack: TASK::TASK_COMBAT_PED(ped, target, 0, 16, 0, 0); break;
            case Order::Wander: TASK::TASK_WANDER_STANDARD(ped, 10.f, 10); break;
            case Order::Flee: TASK::TASK_FLEE_PED(ped, me, 0, 0); break;
            case Order::HandsUp: TASK::TASK_HANDS_UP(ped, -1, me, -1, 0); break;
            case Order::Fight:  // uns contra os outros; sozinho, contra o jogador
                TASK::TASK_COMBAT_PED(ped, list.size() > 1 ? list[(i + 1) % list.size()] : me, 0, 16, 0, 0);
                break;
        }
    }
    return PeopleResult::Done;
}

PeopleResult People::remove(bool guards) {
    std::vector<Ped>& list = guards ? guards_ : others_;
    if (list.empty()) return PeopleResult::Nobody;
    for (const Ped ped : list) {
        if (guards && exists(ped)) PED::REMOVE_PED_FROM_GROUP(ped);
        erase(ped);
    }
    list.clear();
    running_.clear();
    return PeopleResult::Done;
}

void People::tick(double now) {
    if (guards_.empty() || now < nextLook_) return;
    nextLook_ = now + 0.5;
    forgetGone();
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (staying_ || now < attackUntil_ || !ready(me) || vehicleOf(me).valid()) return running_.clear();
    for (const Ped ped : guards_) {
        const auto run = std::find(running_.begin(), running_.end(), ped);
        const float away = distance(ped, me);
        if (PED::IS_PED_IN_COMBAT(ped, Entity{})) {
            if (run != running_.end()) running_.erase(run);
        } else if (away > 8 && run == running_.end()) {
            TASK::TASK_GO_TO_ENTITY(ped, me, -1, 3.f, 3.f);
            running_.push_back(ped);
        } else if (away < 4 && run != running_.end()) {
            TASK::CLEAR_PED_TASKS(ped, TRUE, FALSE);
            PED::SET_PED_AS_GROUP_MEMBER(ped, playerGroup());
            running_.erase(run);
        }
    }
}

PeopleResult People::placeObject(uint64_t model) {
    forgetGone();
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!ready(me)) return PeopleResult::NoPlayer;
    if (objects_.size() >= kMostObjects) return PeopleResult::Full;
    Object made;
    if (!spawnObject(model, ahead(0, 3, 0), &made)) return PeopleResult::Refused;
    ENTITY::SET_ENTITY_VISIBLE(made, TRUE);
    ENTITY::SET_ENTITY_HEADING(made, ENTITY::GET_ENTITY_HEADING(me));
    OBJECT::PLACE_OBJECT_ON_GROUND_PROPERLY(made, FALSE, FALSE);
    ENTITY::FREEZE_ENTITY_POSITION(made, TRUE);
    objects_.push_back(made);
    return PeopleResult::Done;
}

PeopleResult People::moveObject(float forward, float up, float turn) {
    forgetGone();
    if (objects_.empty()) return PeopleResult::Nobody;
    const Object last = objects_.back();
    if (forward != 0 || up != 0)
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(last, ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(last, Vector3{0, forward, up}), FALSE, FALSE, FALSE, 0);
    if (turn != 0) ENTITY::SET_ENTITY_HEADING(last, ENTITY::GET_ENTITY_HEADING(last) + turn);
    return PeopleResult::Done;
}

PeopleResult People::holdObject(bool held) {
    forgetGone();
    if (objects_.empty()) return PeopleResult::Nobody;
    const Object last = objects_.back();
    if (held) ENTITY::ATTACH_ENTITY_TO_ENTITY(last, PLAYER::PLAYER_PED_ID(), 0, Vector3{0, 0.8f, 0.2f}, Vector3{}, FALSE, FALSE, FALSE, FALSE, 2);
    else {
        ENTITY::DETACH_ENTITY(last, FALSE, FALSE);
        ENTITY::FREEZE_ENTITY_POSITION(last, TRUE);
    }
    return PeopleResult::Done;
}

PeopleResult People::removeObject(bool all) {
    forgetGone();
    if (objects_.empty()) return PeopleResult::Nobody;
    do {
        erase(objects_.back());
        objects_.pop_back();
    } while (all && !objects_.empty());
    return PeopleResult::Done;
}

SavedSet People::copyObjects() const {
    SavedSet out{};
    for (const Object object : objects_) {
        if (!exists(object)) continue;
        const uint64_t model = vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, object);
        const Vector3 at = ENTITY::GET_ENTITY_COORDS(object, FALSE);
        const float numbers[] = {at.x, at.y, at.z, ENTITY::GET_ENTITY_HEADING(object)};
        uint32_t words[4];
        memcpy(words, numbers, sizeof(words));
        out.ids.push_back(static_cast<uint32_t>(model >> 32));
        out.ids.push_back(static_cast<uint32_t>(model));
        out.ids.insert(out.ids.end(), words, words + 4);
    }
    return out;
}

PeopleResult People::placeAll(const SavedSet& scene) {
    forgetGone();
    int placed = 0;
    for (size_t i = 0; i + 5 < scene.ids.size(); i += 6) {
        if (objects_.size() >= kMostObjects) return PeopleResult::Full;
        float numbers[4];
        memcpy(numbers, &scene.ids[i + 2], sizeof(numbers));
        const Vector3 at{numbers[0], numbers[1], numbers[2]};
        Object made;
        if (!spawnObject(static_cast<uint64_t>(scene.ids[i]) << 32 | scene.ids[i + 1], at, &made)) continue;
        ENTITY::SET_ENTITY_VISIBLE(made, TRUE);
        ENTITY::FREEZE_ENTITY_POSITION(made, TRUE);
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(made, at, FALSE, FALSE, FALSE, 0);
        ENTITY::SET_ENTITY_HEADING(made, numbers[3]);
        objects_.push_back(made);
        placed++;
    }
    return placed ? PeopleResult::Done : PeopleResult::Refused;
}

PeopleResult People::choose(bool aimed) {
    alignas(16) Ped target{};
    if (aimed) PLAYER::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(PLAYER::GET_PLAYER_INDEX(), reinterpret_cast<Any>(&target));
    else target = nearest({});
    if (!exists(target) || !ENTITY::IS_ENTITY_A_PED(target)) return PeopleResult::Nobody;
    chosen_ = target;
    chosenFrozen_ = false;
    ENTITY::SET_ENTITY_AS_MISSION_ENTITY(chosen_, TRUE, TRUE);
    return PeopleResult::Done;
}

PeopleResult People::createDressed(const SavedSet& look) {
    const PeopleResult made = create(look.model, false, 0);
    if (made == PeopleResult::Done && !look.ids.empty()) wearLook(others_.back(), look);
    return made;
}

PeopleResult People::toChosen(ChosenAct act) {
    if (!exists(chosen_)) return PeopleResult::Nobody;
    const Ped me = PLAYER::PLAYER_PED_ID();
    const Ped who = chosen_;
    switch (act) {
        case ChosenAct::Heal: ENTITY::SET_ENTITY_HEALTH(who, ENTITY::GET_ENTITY_MAX_HEALTH(who, FALSE), Entity{}, FALSE, FALSE); break;
        case ChosenAct::Kill: ENTITY::SET_ENTITY_HEALTH(who, 0, Entity{}, FALSE, FALSE); break;
        case ChosenAct::Freeze: ENTITY::FREEZE_ENTITY_POSITION(who, chosenFrozen_ = !chosenFrozen_); break;
        case ChosenAct::Clone: {
            const auto look = copyLook(who);
            return createDressed(look ? *look : SavedSet{0, vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, who), {}});
        }
        case ChosenAct::Bring: ENTITY::SET_ENTITY_COORDS(who, ahead(0, 2, 0), FALSE, FALSE, FALSE, FALSE, -1.f); break;
        case ChosenAct::GoTo:
            ENTITY::SET_ENTITY_COORDS(me, ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(who, Vector3{0, 2, 0}), FALSE, FALSE, FALSE, FALSE, -1.f);
            break;
        case ChosenAct::Recruit:
            forgetGone();
            if (std::find(guards_.begin(), guards_.end(), who) != guards_.end()) break;
            if (guards_.size() >= kMostGuards) return PeopleResult::Full;
            return enlist(who, joaat("weaponspec_pistol_service_default"));
        case ChosenAct::Attack: TASK::TASK_COMBAT_PED(who, me, 0, 16, 0, 0); break;
        case ChosenAct::HandsUp: TASK::TASK_HANDS_UP(who, -1, me, -1, 0); break;
        case ChosenAct::Delete:
            erase(who);
            chosen_ = {};
            forgetGone();
            break;
    }
    return PeopleResult::Done;
}

PeopleResult driveToWaypoint(float speed) {
    const Ped me = PLAYER::PLAYER_PED_ID();
    const Vehicle vehicle = vehicleOf(me);
    if (!vehicle.valid()) return PeopleResult::NoVehicle;
    if (!HUD::IS_WAYPOINT_ACTIVE()) return PeopleResult::NoWaypoint;
    TASK::TASK_VEHICLE_DRIVE_TO_COORD(me, vehicle, MAP::_GET_WAYPOINT_COORDS(), speed, 0, 0, kDriveLikeTraffic, 10.f, -1.f);
    return PeopleResult::Done;
}

PeopleResult driveAround(float speed) {
    const Ped me = PLAYER::PLAYER_PED_ID();
    const Vehicle vehicle = vehicleOf(me);
    if (!vehicle.valid()) return PeopleResult::NoVehicle;
    TASK::TASK_VEHICLE_DRIVE_WANDER(me, vehicle, speed, kDriveLikeTraffic, FALSE);
    return PeopleResult::Done;
}

PeopleResult stopDriving() {
    TASK::CLEAR_PED_TASKS(PLAYER::PLAYER_PED_ID(), TRUE, FALSE);
    return PeopleResult::Done;
}

namespace { uint32_t g_outfit; }

PeopleResult saveOutfit() {
    if (!hookExtras().outfitSave) return PeopleResult::Refused;
    const uint32_t outfit = hookExtras().outfitSave(PLAYER::PLAYER_PED_ID());
    if (!outfit) return PeopleResult::Refused;
    if (g_outfit) hookExtras().outfitRelease(g_outfit);
    g_outfit = outfit;
    return PeopleResult::Done;
}

PeopleResult wearOutfit(bool nearestPerson) {
    if (!hookExtras().outfitSave || !hookExtras().outfitApply) return PeopleResult::Refused;
    uint32_t outfit = g_outfit;
    if (nearestPerson) {
        const Ped other = nearest({});
        if (!other.valid()) return PeopleResult::Nobody;
        outfit = hookExtras().outfitSave(other);
    }
    if (!outfit) return PeopleResult::Nobody;
    const bool worn = hookExtras().outfitApply(PLAYER::PLAYER_PED_ID(), outfit) != FALSE;
    if (nearestPerson) hookExtras().outfitRelease(outfit);
    return worn ? PeopleResult::Done : PeopleResult::Refused;
}

PeopleResult playScenario(uint32_t scenario) {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!ready(me)) return PeopleResult::NoPlayer;
    TASK::CLEAR_PED_TASKS(me, TRUE, FALSE);
    if (scenario) TASK::TASK_START_SCENARIO_IN_PLACE_HASH(me, scenario, -1, TRUE, 0, ENTITY::GET_ENTITY_HEADING(me), FALSE);
    return PeopleResult::Done;
}

}  // namespace vicemenu
