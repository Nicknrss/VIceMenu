#include "game/effects.h"

#include <algorithm>

#include "game/vehicles.h"
#include "game/weapons.h"
#include "natives.h"

namespace vicemenu {

namespace {

constexpr int kVitals = 6;
constexpr int kStars = 5;

bool exists(Entity entity) { return entity.valid() && ENTITY::DOES_ENTITY_EXIST(entity); }

void fillVitals(Ped ped) {
    for (int i = 0; i < kVitals; i++) {
        const float most = PED::VI_GET_PED_VITAL_MAX(ped, i);
        if (most > 0) PED::VI_SET_PED_VITAL(ped, most, i);
    }
}

}  // namespace

void healPlayer() {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!exists(me)) return;
    ENTITY::SET_ENTITY_HEALTH(me, ENTITY::GET_ENTITY_MAX_HEALTH(me, FALSE), Entity{}, FALSE, FALSE);
    fillVitals(me);
}

void cleanPlayer() {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!exists(me)) return;
    PED::CLEAR_PED_BLOOD_DAMAGE(me);
    PED::CLEAR_PED_ENV_DIRT(me);
    PED::CLEAR_PED_WETNESS(me);
}

int wantedLevel() { return PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_PED_ID()); }

void setWanted(int level) {
    const Ped me = PLAYER::PLAYER_PED_ID();
    PLAYER::SET_MAX_WANTED_LEVEL(kStars);
    if (level < wantedLevel()) PLAYER::CLEAR_PLAYER_WANTED_LEVEL(me);
    if (level > 0) PLAYER::VI_RAISE_PLAYER_WANTED_LEVEL(me, level);
}

int clockHour() { return CLOCK::GET_CLOCK_HOURS(); }
void setClockHour(int hour) { CLOCK::SET_CLOCK_TIME(hour, CLOCK::GET_CLOCK_MINUTES(), 0, FALSE); }

void setWeather(const char* type) {
    if (type) MISC::SET_WEATHER_TYPE(joaat(type), TRUE, TRUE, TRUE, 0.f, TRUE, FALSE);
    else MISC::CLEAR_WEATHER_TYPE_PERSIST();
}

void skipSong() { AUDIO::SKIP_RADIO_FORWARD(); }

void Effects::tick(const Cheats& want, double now, bool swapped) {
    world(want);
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (exists(me)) {
        player(want, now, swapped);
        const bool changed = want.neverWanted != was_.neverWanted || want.policeIgnore != was_.policeIgnore ||
                             want.everyoneIgnore != was_.everyoneIgnore || want.wantedOnce >= 0;
        if (now >= lawAt_ || changed) {
            lawAt_ = now + 0.25;
            law(want);
        }
        vehicle(want, now);
    }
    was_ = want;
}

void Effects::player(const Cheats& want, double now, bool swapped) {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (ped_ != me) {
        // Trocou de personagem: quem ficou para trás volta ao normal.
        if (exists(ped_) && !swapped) {
            if (was_.invincible) ENTITY::SET_ENTITY_INVINCIBLE(ped_, FALSE);
            if (was_.invisible) ENTITY::SET_ENTITY_VISIBLE(ped_, TRUE);
        }
        ped_ = me;
    }
    if (want.invincible || was_.invincible) ENTITY::SET_ENTITY_INVINCIBLE(me, want.invincible);
    if (want.invisible || was_.invisible) ENTITY::SET_ENTITY_VISIBLE(me, !want.invisible);
    if (want.noRagdoll || was_.noRagdoll) PED::SET_PED_CAN_RAGDOLL(me, !want.noRagdoll);
    if (want.infiniteAmmo || was_.infiniteAmmo) WEAPON::SET_PED_INFINITE_AMMO_CLIP(me, want.infiniteAmmo);
    if (want.runSpeed != 1 || was_.runSpeed != 1) PED::SET_PED_MOVE_RATE_OVERRIDE(me, static_cast<float>(want.runSpeed));
    if (want.stamina && now >= vitalsAt_) {
        vitalsAt_ = now + 0.5;
        fillVitals(me);
    }
    // O pulo do jogo desfaz um empurrão só: ele é repetido por um instante.
    const bool jumping = want.superJump && PED::IS_PED_JUMPING(me);
    if (jumping && !jumping_) jumpUntil_ = now + 0.3;
    jumping_ = jumping;
    if (now < jumpUntil_) {
        const Vector3 ahead = ENTITY::GET_ENTITY_FORWARD_VECTOR(me);
        const float speed = std::min(ENTITY::GET_ENTITY_SPEED(me), 12.f);
        ENTITY::SET_ENTITY_VELOCITY(me, Vector3{ahead.x * speed, ahead.y * speed, 12.f});
    }
}

void Effects::law(const Cheats& want) {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (want.neverWanted) {
        if (!was_.neverWanted) {
            const int most = PLAYER::GET_MAX_WANTED_LEVEL();
            maxWanted_ = most > 0 ? most : kStars;
        }
        PLAYER::SET_MAX_WANTED_LEVEL(0);
        if (wantedLevel() > 0) PLAYER::CLEAR_PLAYER_WANTED_LEVEL(me);
    } else {
        if (was_.neverWanted) PLAYER::SET_MAX_WANTED_LEVEL(maxWanted_);
        if (want.wantedOnce >= 0) setWanted(want.wantedOnce);
        else if (want.wantedLock >= 0 && wantedLevel() != want.wantedLock) setWanted(want.wantedLock);
    }
    if (want.policeIgnore || was_.policeIgnore) PLAYER::SET_POLICE_IGNORE_PLAYER(me, want.policeIgnore);
    if (want.everyoneIgnore || was_.everyoneIgnore) PLAYER::SET_EVERYONE_IGNORE_PLAYER(me, want.everyoneIgnore);
}

void Effects::vehicle(const Cheats& want, double now) {
    const Vehicle mine = vehicleOf(PLAYER::PLAYER_PED_ID());
    if (mine != vehicle_) {
        if (exists(vehicle_)) {
            if (was_.vehicleInvincible) ENTITY::SET_ENTITY_INVINCIBLE(vehicle_, FALSE);
            if (was_.enginePower != 1) VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE(vehicle_, 1.f);
        }
        vehicle_ = mine;
        cleanAt_ = 0;
    }
    if (!exists(mine)) return;
    if (want.vehicleInvincible || was_.vehicleInvincible) {
        ENTITY::SET_ENTITY_INVINCIBLE(mine, want.vehicleInvincible);
        VEHICLE::SET_VEHICLE_TYRES_CAN_BURST(mine, !want.vehicleInvincible);
    }
    if (want.enginePower != 1 || was_.enginePower != 1) VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE(mine, static_cast<float>(want.enginePower));
    if (want.noTrackers && now >= cleanAt_) {
        cleanAt_ = now + 5;
        removeTrackers(mine);
    }
}

void Effects::world(const Cheats& want) {
    if (want.gameSpeed != 1 || was_.gameSpeed != 1) MISC::SET_TIME_SCALE(static_cast<float>(want.gameSpeed));
    if (want.clockStopped != was_.clockStopped) CLOCK::PAUSE_CLOCK(want.clockStopped, FALSE);
    if (want.traffic != 1) {
        const float cars = static_cast<float>(want.traffic);
        VEHICLE::SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(cars);
        VEHICLE::SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(cars);
        VEHICLE::SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(cars);
    }
    if (want.people != 1) {
        PED::SET_PED_DENSITY_MULTIPLIER_THIS_FRAME(static_cast<float>(want.people));
        PED::SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME(static_cast<float>(want.people));
    }
}

}  // namespace vicemenu
