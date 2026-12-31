#include "game/arsenal.h"

#include <algorithm>

#include "core/hook_extras.h"
#include "game/weapons.h"
#include "natives.h"

namespace vicemenu {

namespace {
bool carries(Ped ped, uint32_t weapon) { return WEAPON::HAS_PED_GOT_WEAPON(ped, weapon, 0, FALSE) != FALSE; }
}  // namespace

std::vector<uint32_t> weaponsCarried() {
    std::vector<uint32_t> out;
    const Ped me = PLAYER::PLAYER_PED_ID();
    for (const WeaponModel& weapon : weaponModels())
        if (carries(me, weaponKey(weapon))) out.push_back(weaponKey(weapon));
    return out;
}

bool dropWeaponInHand() {
    const Ped me = PLAYER::PLAYER_PED_ID();
    const size_t before = weaponsCarried().size();
    // O jogo escreve o identificador da arma com instruções alinhadas em 16 bytes.
    alignas(16) uint64_t guid[8] = {};
    if (!WEAPON::VI_GET_CURRENT_PED_WEAPON_GUID(me, reinterpret_cast<Any>(guid))) return false;
    WEAPON::_REMOVE_WEAPON_FROM_PED_BY_GUID(me, reinterpret_cast<Any>(guid), joaat("default"));
    for (int frame = 0; frame < 5; frame++) scriptWait(0);
    return weaponsCarried().size() < before;
}

int dropAllWeapons() {
    const Ped me = PLAYER::PLAYER_PED_ID();
    int dropped = 0;
    for (const uint32_t weapon : weaponsCarried()) {
        WEAPON::SET_CURRENT_PED_WEAPON(me, weapon, TRUE, 0, FALSE, FALSE, 0);
        for (int frame = 0; frame < 5; frame++) scriptWait(0);
        dropped += dropWeaponInHand();
    }
    return dropped;
}

int giveWeapons(const std::vector<uint32_t>& weapons) {
    const auto give = hookExtras().giveWeapon;
    if (!give) return -1;
    int given = 0;
    for (const uint32_t weapon : weapons) given += give(PLAYER::PLAYER_PED_ID(), weapon) != FALSE;
    return given;
}

}  // namespace vicemenu
