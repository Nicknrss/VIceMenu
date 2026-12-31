// As armas que o menu oferece. Não depende do jogo.
#pragma once
#include <cstdint>
#include <string_view>

#include "game/models.h"

namespace vicemenu {

enum class WeaponGroup { Pistols, Revolvers, Smgs, Shotguns, Rifles, Snipers, Heavy, Thrown, Melee, Tools, Count };
struct WeaponModel { WeaponGroup group; const char* spec; const char* name; };  // spec sem o "weaponspec_"

Span<WeaponModel> weaponModels();
uint32_t joaat(std::string_view text);  // em minúsculas, como o jogo
uint32_t weaponKey(const WeaponModel& weapon);

}  // namespace vicemenu
