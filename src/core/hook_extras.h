// Funções que o ViceHook 0.3.x não tinha. São procuradas ao usar: num ViceHook antigo ficam nulas, e o menu avisa.
#pragma once
#include <cstdint>
#include <string>

#include "main.h"

namespace vicemenu {

enum class Account { Wallet = 0, Stash = 1, Bank = 2 };

struct HookExtras {
    int64_t (*moneyGet)(int which) = nullptr;
    BOOL (*moneyAdd)(int which, int64_t amount) = nullptr;
    BOOL (*giveWeapon)(Ped ped, uint32_t weapon) = nullptr;
    int (*getVehicleParts)(Vehicle vehicle, uint32_t* out, int cap) = nullptr;
    BOOL (*addVehiclePart)(Vehicle vehicle, uint32_t part) = nullptr;
    BOOL (*removeVehiclePart)(Vehicle vehicle, uint32_t part) = nullptr;
    BOOL (*vehiclePaintNearest)(Vehicle vehicle, int slot, uint32_t rgb, uint32_t* part, uint32_t* colour, float* distance) = nullptr;
    uint32_t (*outfitSave)(Ped ped) = nullptr;
    BOOL (*outfitApply)(Ped ped, uint32_t outfit) = nullptr;
    void (*outfitRelease)(uint32_t outfit) = nullptr;
    int (*worldGetNear)(int kind, const Vector3* pos, float radius, Entity* out, int cap) = nullptr;
    int (*raycast)(const Vector3* from, const Vector3* to, int flags, Entity ignore, int options, VhRayHit* hit) = nullptr;
    BOOL (*worldToScreen)(const Vector3* at, float* x, float* y) = nullptr;
    BOOL (*gravitySet)(HMODULE module, float strength) = nullptr;
    BOOL (*gravityReset)(HMODULE module) = nullptr;
    uint32_t (*holdGameSaves)(DWORD ms) = nullptr;
    uint32_t (*radioStationNow)() = nullptr;
    BOOL (*cameraViewModeSet)(int mode) = nullptr;
    BOOL (*keyIsDown)(int vk) = nullptr;
    BOOL (*getPadState)(VhPad* out) = nullptr;
    int (*keyToText)(DWORD vk, char* out, int cap) = nullptr;
    decltype(&::pedWornKeys) pedWornKeys = nullptr;
    decltype(&::pedWornEquip) pedWornEquip = nullptr;
    decltype(&::pedWornRemove) pedWornRemove = nullptr;
    decltype(&::giveItem) giveItem = nullptr;
    decltype(&::radioStationTune) radioStationTune = nullptr;
    decltype(&::vehiclePlateSet) vehiclePlateSet = nullptr;
    decltype(&::vehicleHandlingSet) vehicleHandlingSet = nullptr;
    decltype(&::vehicleHandlingGet) vehicleHandlingGet = nullptr;
    decltype(&::vehicleHandlingReset) vehicleHandlingReset = nullptr;
    decltype(&::weaponStatSet) weaponStatSet = nullptr;
    decltype(&::weaponStatClear) weaponStatClear = nullptr;
    decltype(&::spawnPedOutfit) spawnPedOutfit = nullptr;
    decltype(&::unloadHandlerRegister) unloadHandlerRegister = nullptr;
    decltype(&::getHookVersion) getHookVersion = nullptr;
    decltype(&::getGameBuildName) getGameBuildName = nullptr;
};

const HookExtras& hookExtras();
std::string missingHookFunctions();  // as que este ViceHook não tem, ou que não servem neste jogo
HMODULE thisModule();  // o .asi, para as funções que perguntam quem chama

}  // namespace vicemenu
