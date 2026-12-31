# VIceMenu

![VIceMenu open on its main page, over a sunset avenue](docs/images/menu.webp)

The in-game menu of [VIceStation](https://github.com/Nicknrss/VIceStation): one menu, the same in every port. Story mode only.

**Status:** early version. It passes its tests against a simulated ViceHook, but the new teleport and honor of version 0.5.1 **have not been tried in the game yet**. Back up your saves first.

## A look at it

| Vehicles | Workshop | Characters |
| :---: | :---: | :---: |
| ![Supercars page with an Emerus just delivered](docs/images/vehicles.webp) | ![Workshop page with the main color set to red](docs/images/workshop.webp) | ![Characters page after swapping to Niko Bellic](docs/images/characters.webp) |
| **Weapons** | **VIce Codex guide** | **On your phone** |
| ![Weapons page after receiving every weapon](docs/images/weapons.webp) | ![Guide page with treasures, watches and hidden packages](docs/images/codex.webp) | ![The menu's page on a phone, with tuning controls](docs/images/phone.webp) |

<sub>The menu's real pages, drawn by the plugin outside the game. The scenery behind them is our own illustration, not a GTA VI screenshot.</sub>

## What it does

- **Player and police:** invincible, health, stamina, speed, super jump, super punch, force field; lose, choose or lock the wanted level.
- **Honor:** Jason's and Lucia's criminal profile, each on its own, changed at once and with a lock.
- **Teleport:** lands on top of whatever is there, be it a roof, a road or water, or as many metres above it as you choose.
- **Money and weapons:** wallet, stash, bank, 73 weapons, saved sets and nine weapon modes.
- **Vehicles:** 280 models with no tracker on them, a workshop with paint, wheels and nearly 4,000 body parts, tuning, plates, autopilot and saved vehicles.
- **Characters and looks:** Niko Bellic (the credits' "Hitman"), Brian, Vicki and about 300 others, saved looks and more than 4,000 clothes. Go back to your own character before you save: a save made as someone else can load with the wrong lead.
- **People, animals and objects:** bodyguards, an inspector, 260 animals, 3,300 objects and saved builds.
- **World:** time, weather, traffic, radio, disasters, cameras, flying, radar and speedometer.
- **[VIce Codex](https://github.com/Nicknrss/vice-codex) guide:** 7,800 places to teleport to, collectibles included, and safe codes. Place names are in Portuguese.
- **On your phone:** scan a QR code and use the menu from there, on your home network only.
- **Search, favorites (Alt+1 to 9)** and 8 languages.

## Getting it

Download `VIceMenu.exe` from the [releases](https://github.com/Nicknrss/VIceMenu/releases), add your port's folder and turn the menu on. In the game, press **F4** (**F2** in VIctory Bogdy) or **RB + D-pad down**. The zip has the loose files, for the port's `mods` folder.

## About

VIceMenu is a plugin for [ViceHook](https://github.com/0x000NULL/vicehook). The menu's own code is written for this project; teleport and honor were inspired by Bogdy Menu, credited below.

It will also come inside VIceStation. On its own, it is a single `VIceMenu.exe` that turns the menu on or off in a port's folder.

## Building

Visual Studio 2022 Build Tools with C++ and CMake, then `.\build.ps1`. It compiles everything and runs the tests, which don't need the game.

## Licence

GPL-3.0, see `LICENSE`.

## Third-party parts

- ViceHook SDK and `ViceHook.dll`: MIT, see `third_party/vicehook/LICENSE`. It links MinHook (BSD 2-Clause).
- Native names and signatures: the GTA VI NativeDB from ScriptHook VI, CC BY 4.0, see `third_party/vicehook/NOTICE.md`.
- Character and vehicle model names: [gta6-hash-database](https://github.com/NotHGM/gta6-hash-database) by NotHGM, MIT, see `third_party/gta6-hash-database-LICENSE`.
- How the game keeps the honor of Jason and Lucia: [Honor Editor](https://github.com/noburuboer/gta6-honor-editor) by noburu, MIT, see `third_party/honor-editor-LICENSE`.
- Teleport and honor: inspired by and adapted from [Bogdy Menu](https://github.com/ByBogdy/bogdy-menu) by ByBogdy, itself based on [Kerosene](https://github.com/ACDevkit/Kerosene) by ACDevkit, MIT, see `third_party/bogdy-menu-LICENSE`.
- Places of the VIce Codex guide: Open GTA 6 Map and gtadb.org, CC BY 4.0, adapted, see `third_party/leonida-map-LICENSE`.

No game code or assets are included. Not affiliated with Rockstar Games or Take-Two Interactive.
