// O que fica ligado enquanto o jogador quiser. As chaves de ligar e desligar são guardadas no settings.ini; o resto vale
// até o jogo fechar.
#pragma once
#include <iterator>

namespace vicemenu {

struct Cheats {
    bool invincible = false, invisible = false, stamina = false, noRagdoll = false, superJump = false;
    bool neverWanted = false, policeIgnore = false, everyoneIgnore = false;
    bool infiniteAmmo = false;
    bool vehicleInvincible = false, noTrackers = false;
    bool speedometer = false, crosshair = false, infoPanel = false, markPeople = false, markVehicles = false, radar = false, cleanScreen = false;
    bool oneHit = false, superPunch = false, forceField = false, groundSlam = false, perfectAim = false;
    bool endlessFuel = false, vehicleJump = false, fewerCops = false;

    // Só até o jogo fechar
    double runSpeed = 1, enginePower = 1, traffic = 1, people = 1, gameSpeed = 1;
    int wantedPick = 3, wantedLock = -1;  // -1: solto
    int wantedOnce = -1;                  // pedido de uma vez só; quem atende volta para -1
    bool clockStopped = false;
    int gunMode = 0;      // GunMode, em game/powers.h
    int disaster = 0;     // Disaster, idem
    int cameraMode = 0;   // CameraMode, idem
    double gravity = 9.8;
    double maxHealth = 1;  // vezes a do personagem
    bool nightVision = false, heatVision = false;
    bool walletLocked = false, bankLocked = false;
    int guide = -1;    // categoria do VIce Codex marcada na tela; -1: nenhuma
    double wind = -1;  // -1: o do clima
};

struct CheatKey { const char* key; bool Cheats::*value; };
constexpr CheatKey kCheatKeys[] = {
    {"vm.invincible", &Cheats::invincible},       {"vm.invisible", &Cheats::invisible},
    {"vm.stamina", &Cheats::stamina},             {"vm.no_ragdoll", &Cheats::noRagdoll},
    {"vm.super_jump", &Cheats::superJump},        {"vm.never_wanted", &Cheats::neverWanted},
    {"vm.police_ignore", &Cheats::policeIgnore},  {"vm.everyone_ignore", &Cheats::everyoneIgnore},
    {"vm.infinite_ammo", &Cheats::infiniteAmmo},  {"vm.vehicle_invincible", &Cheats::vehicleInvincible},
    {"vm.no_trackers", &Cheats::noTrackers},      {"vm.speedometer", &Cheats::speedometer},
    {"vm.crosshair", &Cheats::crosshair},         {"vm.info_panel", &Cheats::infoPanel},
    {"vm.mark_people", &Cheats::markPeople},      {"vm.mark_vehicles", &Cheats::markVehicles},
    {"vm.radar", &Cheats::radar},                 {"vm.clean_screen", &Cheats::cleanScreen},
    {"vm.one_hit", &Cheats::oneHit},              {"vm.super_punch", &Cheats::superPunch},
    {"vm.force_field", &Cheats::forceField},      {"vm.ground_slam", &Cheats::groundSlam},
    {"vm.perfect_aim", &Cheats::perfectAim},      {"vm.endless_fuel", &Cheats::endlessFuel},
    {"vm.vehicle_jump", &Cheats::vehicleJump},    {"vm.fewer_cops", &Cheats::fewerCops},
};

}  // namespace vicemenu
