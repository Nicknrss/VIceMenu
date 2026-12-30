# VIceMenu

The in-game menu of [VIceStation](https://github.com/Nicknrss/VIceStation): one menu, the same in every port. Story mode only.

**Status:** early version. It passes its tests against a simulated ViceHook, but **has not been tried in the game yet**. Back up your saves first.

## What it does

- **Characters:** swap Jason or Lucia for Niko Bellic (the credits' "Hitman"), Brian, Vicki and about 300 others, and go back. Go back before you save: a save made as someone else, the autosave included, can load with the wrong lead.
- **Vehicles:** 281 models in 16 types, from supercars to boats and planes, plus repair and remove.
- **Settings:** size, side of the screen, theme and 8 languages.

Player, weapons, teleport, world and music come next.

## Getting it

Download `VIceMenu.exe` from the [releases](https://github.com/Nicknrss/VIceMenu/releases), add your port's folder and turn the menu on. In the game, press **F4** (**F2** in VIctory Bogdy) or **RB + D-pad down**. The zip has the loose files, for the port's `mods` folder.

## About

VIceMenu is a plugin for [ViceHook](https://github.com/0x000NULL/vicehook). The menu's own code is written from scratch for this project.

It will also come inside VIceStation. On its own, it is a single `VIceMenu.exe` that turns the menu on or off in a port's folder.

## From the same author

- **[VIceStation](https://github.com/Nicknrss/VIceStation):** installs, tunes and starts the PC ports.
- **[VIceTubeRadio](https://github.com/Nicknrss/VIceTubeRadio):** YouTube Music as a station on the game's radio, with your phone as the remote. Early version.
- **[VIce Codex](https://github.com/Nicknrss/vice-codex):** the 100% guide that reads your save. In development.

## Building

Visual Studio 2022 Build Tools with C++ and CMake, then `.\build.ps1`. It compiles everything and runs the tests, which don't need the game.

## Licence

GPL-3.0, see `LICENSE`.

## Third-party parts

- ViceHook SDK and `ViceHook.dll`: MIT, see `third_party/vicehook/LICENSE`. It links MinHook (BSD 2-Clause).
- Native names and signatures: the GTA VI NativeDB from ScriptHook VI, CC BY 4.0, see `third_party/vicehook/NOTICE.md`.
- Character and vehicle model names: [gta6-hash-database](https://github.com/NotHGM/gta6-hash-database) by NotHGM, MIT, see `third_party/gta6-hash-database-LICENSE`.

No game code or assets are included. Not affiliated with Rockstar Games or Take-Two Interactive.
