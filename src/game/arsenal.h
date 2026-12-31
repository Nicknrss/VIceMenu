// Tirar armas e guardar conjuntos. Só dentro da fibra de trabalho.
#pragma once
#include <vector>
#include <cstdint>

namespace vicemenu {

bool dropWeaponInHand();  // false: mãos vazias, ou o jogo não tirou
int dropAllWeapons();     // quantas saíram
std::vector<uint32_t> weaponsCarried();
int giveWeapons(const std::vector<uint32_t>& weapons);  // -1: ViceHook antigo

}  // namespace vicemenu
