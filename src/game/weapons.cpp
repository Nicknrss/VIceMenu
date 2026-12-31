// Identificadores do gta6-hash-database (MIT, NotHGM). Os nomes de exibição e os grupos são deste projeto.
#include "game/weapons.h"

#include <iterator>
#include <string>

namespace vicemenu {

namespace {
using G = WeaponGroup;
const WeaponModel kWeapons[] = {
    {G::Pistols, "pistol_service_default", "Service Pistol"},
    {G::Pistols, "pistol_civilian_default", "Civilian Pistol"},
    {G::Pistols, "pistol_tactical_default", "Tactical Pistol"},
    {G::Pistols, "pistol_military_default", "Military Pistol"},
    {G::Pistols, "pistol_military_burst", "Military Pistol (burst)"},
    {G::Pistols, "pistol_polymer_default", "Polymer Pistol"},
    {G::Pistols, "pistol_polymer_auto", "Polymer Pistol (automatic)"},
    {G::Pistols, "pistol_fiftycal_default", "Pistol .50"},
    {G::Revolvers, "revolver_civilian_default", "Civilian Revolver"},
    {G::Revolvers, "revolver_compact_default", "Compact Revolver"},
    {G::Revolvers, "revolver_heavy_default", "Heavy Revolver"},
    {G::Revolvers, "revolver_long_default", "Long Revolver"},
    {G::Revolvers, "revolver_magnum_default", "Magnum Revolver"},
    {G::Smgs, "smg_micro_default", "Micro SMG"},
    {G::Smgs, "smg_machine_default", "Machine Pistol"},
    {G::Smgs, "smg_compact_default", "Compact SMG"},
    {G::Smgs, "smg_compact_short", "Compact SMG (short)"},
    {G::Smgs, "smg_tactical_default", "Tactical SMG"},
    {G::Smgs, "smg_assault_default", "Assault SMG"},
    {G::Smgs, "smg_combatpdw_default", "Combat PDW"},
    {G::Smgs, "smg_heavy_default", "Heavy SMG"},
    {G::Shotguns, "shotgun_pumpaction_default", "Pump Shotgun"},
    {G::Shotguns, "shotgun_pumpaction_short", "Pump Shotgun (short)"},
    {G::Shotguns, "shotgun_double_default", "Double-barrel Shotgun"},
    {G::Shotguns, "shotgun_double_short", "Double-barrel Shotgun (sawn-off)"},
    {G::Shotguns, "shotgun_sbs_default", "Side-by-side Shotgun"},
    {G::Shotguns, "shotgun_sbs_short", "Side-by-side Shotgun (sawn-off)"},
    {G::Shotguns, "shotgun_semiauto_default", "Semi-auto Shotgun"},
    {G::Shotguns, "shotgun_semiauto_short", "Semi-auto Shotgun (short)"},
    {G::Shotguns, "shotgun_combat_default", "Combat Shotgun"},
    {G::Shotguns, "shotgun_assault_default", "Assault Shotgun"},
    {G::Shotguns, "shotgun_auto_default", "Automatic Shotgun"},
    {G::Rifles, "autorifle_assault_default", "Assault Rifle"},
    {G::Rifles, "autorifle_assault_short", "Assault Rifle (short)"},
    {G::Rifles, "autorifle_battle_default", "Battle Rifle"},
    {G::Rifles, "autorifle_bullpup_default", "Bullpup Rifle"},
    {G::Rifles, "autorifle_carbine_default", "Carbine"},
    {G::Rifles, "autorifle_special_default", "Special Rifle"},
    {G::Rifles, "tacrifle_carbine_default", "Tactical Carbine"},
    {G::Rifles, "tacrifle_hunting_default", "Hunting Rifle"},
    {G::Rifles, "tacrifle_sporting_default", "Sporting Rifle"},
    {G::Snipers, "tacrifle_marksman_default", "Marksman Rifle"},
    {G::Snipers, "tacrifle_marksman_adv", "Marksman Rifle (advanced)"},
    {G::Snipers, "sniper_country_default", "Country Sniper"},
    {G::Snipers, "sniper_hunter_default", "Hunter Sniper"},
    {G::Snipers, "sniper_hunter_adv", "Hunter Sniper (advanced)"},
    {G::Snipers, "sniper_service_default", "Service Sniper"},
    {G::Snipers, "sniper_heavy_default", "Heavy Sniper"},
    {G::Heavy, "heavy_combatmg_default", "Combat MG"},
    {G::Heavy, "heavy_gpmg_default", "General Purpose MG"},
    {G::Heavy, "launched_rpg_default", "RPG"},
    {G::Heavy, "launched_grenade_default", "Grenade Launcher"},
    {G::Heavy, "launched_compactgl_default", "Compact Grenade Launcher"},
    {G::Thrown, "thrown_grenade_default", "Grenade"},
    {G::Thrown, "thrown_molotov_default", "Molotov"},
    {G::Thrown, "thrown_flashbang_default", "Flashbang"},
    {G::Thrown, "thrown_bomb_default", "Bomb"},
    {G::Melee, "melee_bat_default", "Baseball Bat"},
    {G::Melee, "melee_knife_default", "Knife"},
    {G::Melee, "melee_knife_combat", "Combat Knife"},
    {G::Melee, "melee_knife_survival", "Survival Knife"},
    {G::Melee, "melee_knife_switchblade", "Switchblade"},
    {G::Melee, "melee_machete_default", "Machete"},
    {G::Melee, "melee_knuckle_default", "Brass Knuckles"},
    {G::Melee, "melee_poolcue_default", "Pool Cue"},
    {G::Melee, "melee_hammer_01a", "Hammer"},
    {G::Melee, "melee_wrench_01a", "Wrench"},
    {G::Melee, "melee_pipe_01a", "Pipe"},
    {G::Melee, "melee_cleaver_01a", "Cleaver"},
    {G::Tools, "tool_fuelcan_default", "Fuel Can"},
    {G::Tools, "tool_binoculars_default", "Binoculars"},
    {G::Tools, "tool_camera_default", "Camera"},
    {G::Tools, "tool_detector_default", "Metal Detector"},
};
}  // namespace

Span<WeaponModel> weaponModels() { return {kWeapons, std::size(kWeapons)}; }

uint32_t joaat(std::string_view text) {
    uint32_t h = 0;
    for (char c : text) {
        h += static_cast<unsigned char>(c >= 'A' && c <= 'Z' ? c + 32 : c);
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    return h + (h << 15);
}

uint32_t weaponKey(const WeaponModel& weapon) { return joaat(std::string("weaponspec_") + weapon.spec); }

}  // namespace vicemenu
