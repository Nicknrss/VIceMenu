#include "core/hook_extras.h"

#include <type_traits>

namespace vicemenu {

const HookExtras& hookExtras() {
    static const HookExtras extras = [] {
        HookExtras out;
        const HMODULE hook = GetModuleHandleW(L"ViceHook.dll");
#define FIND(name) out.name = reinterpret_cast<decltype(out.name)>(GetProcAddress(hook, #name))
        FIND(moneyGet);
        FIND(moneyAdd);
        FIND(giveWeapon);
        FIND(getVehicleParts);
        FIND(addVehiclePart);
        FIND(removeVehiclePart);
        FIND(vehiclePaintNearest);
        FIND(outfitSave);
        FIND(outfitApply);
        FIND(outfitRelease);
        FIND(worldGetNear);
        FIND(raycast);
        FIND(worldToScreen);
        FIND(gravitySet);
        FIND(gravityReset);
        FIND(holdGameSaves);
        FIND(radioStationNow);
        FIND(cameraViewModeSet);
        FIND(keyIsDown);
        FIND(getPadState);
        FIND(keyToText);
        FIND(pedWornKeys);
        FIND(pedWornEquip);
        FIND(pedWornRemove);
        FIND(giveItem);
        FIND(radioStationTune);
        FIND(vehiclePlateSet);
        FIND(vehicleHandlingSet);
        FIND(vehicleHandlingGet);
        FIND(vehicleHandlingReset);
        FIND(weaponStatSet);
        FIND(weaponStatClear);
        FIND(spawnPedOutfit);
        FIND(unloadHandlerRegister);
        FIND(getHookVersion);
        FIND(getGameBuildName);
#undef FIND
        return out;
    }();
    return extras;
}

std::string missingHookFunctions() {
    static constexpr const char* kNames[] = {"moneyGet", "moneyAdd", "giveWeapon", "getVehicleParts", "addVehiclePart", "removeVehiclePart", "vehiclePaintNearest", "outfitSave", "outfitApply", "outfitRelease", "worldGetNear", "raycast", "worldToScreen", "gravitySet", "gravityReset", "holdGameSaves", "radioStationNow", "cameraViewModeSet", "keyIsDown", "getPadState", "keyToText", "pedWornKeys", "pedWornEquip", "pedWornRemove", "giveItem", "radioStationTune", "vehiclePlateSet", "vehicleHandlingSet", "vehicleHandlingGet", "vehicleHandlingReset", "weaponStatSet", "weaponStatClear", "spawnPedOutfit", "unloadHandlerRegister", "getHookVersion", "getGameBuildName"};
    const HMODULE hook = GetModuleHandleW(L"ViceHook.dll");
    const auto works = reinterpret_cast<int (*)(const char*)>(GetProcAddress(hook, "getHookFeature"));
    std::string out;
    for (const char* name : kNames)
        if (!GetProcAddress(hook, name) || (works && works(name) == 0)) out += (out.empty() ? "" : ", ") + std::string(name);
    return out;
}

HMODULE thisModule() {
    HMODULE module = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<const wchar_t*>(&thisModule), &module);
    return module;
}

}  // namespace vicemenu
