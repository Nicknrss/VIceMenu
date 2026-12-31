# VIceMenu

![VIceMenu open on its main page, over a sunset avenue](docs/images/menu.webp)

The in-game menu of [VIceStation](https://github.com/Nicknrss/VIceStation): one menu, the same in every port. Story mode only.

**Status:** early version. It passes its tests against a simulated ViceHook, but version 0.6.0 **has not been tried in the game yet**. Back up your saves first.

## A look at it

| Vehicle | Teleport |
| :---: | :---: |
| ![Vehicle page](docs/images/vehicles.webp) | ![Teleport page, after going to the waypoint](docs/images/teleport.webp) |
| **Criminal profile** | **Sandbox** |
| ![Jason's and Lucia's criminal profile](docs/images/honor.webp) | ![Sandbox page](docs/images/sandbox.webp) |
| **VIce Codex guide** | |
| ![Guide page with treasures, watches and hidden packages](docs/images/codex.webp) | |

<sub>The menu's real pages, drawn by the plugin outside the game. The scenery behind them is our own illustration, not a GTA VI screenshot.</sub>

## What it does

Everything the menu of VIceStation 3.7.1 did: player and police, criminal profile, wardrobe and models, weapons, vehicles and Mod Shop, music, teleport, peds and bodyguards, world and weather, Spooner, Sandbox, cameras, visuals, key bindings, favourites, search and a page for your phone.

What VIceMenu adds:

- **Its own look:** the sunset panel, icons, notifications and header.
- **[VIce Codex](https://github.com/Nicknrss/vice-codex) guide:** 7,800 places to teleport to, collectibles included, markers around you and 98 safe codes. Place names are in Portuguese.
- **Live position:** off by default; writes where you are to a file on your PC, for VIce Codex.
- **Arrive higher up:** land on the roof, road or water, or up to 100 metres above it.
- **VIceStation:** the same shortcut and language in every port.

8 languages; some of the longer texts are still in English. Go back to your own character before you save: a save made as someone else can load with the wrong lead.

## Getting it

Download `VIceMenu.exe` from the [releases](https://github.com/Nicknrss/VIceMenu/releases), add your port's folder and turn the menu on. In the game, press **F4** (**F2** in VIctory Bogdy) or **RB + D-pad down**. The zip has the loose files, for the port's `mods` folder.

## About

VIceMenu is a plugin for [ViceHook](https://github.com/0x000NULL/vicehook). It was inspired by [Bogdy Menu](https://github.com/ByBogdy/bogdy-menu), by ByBogdy, and uses its code. It is not the official Bogdy Menu: report VIceMenu's problems here.

It will also come inside VIceStation. On its own, it is a single `VIceMenu.exe` that turns the menu on or off in a port's folder.

## Building

Visual Studio 2022 Build Tools with C++ and CMake, then `.\build.ps1`. It compiles everything and runs the tests, which don't need the game.

## Licence

GPL-3.0, see `LICENSE`.

## Third-party parts

- ViceHook SDK and `ViceHook.dll`: MIT, see `third_party/vicehook/LICENSE`. It links MinHook (BSD 2-Clause).
- Native names and signatures: the GTA VI NativeDB from ScriptHook VI, CC BY 4.0, see `third_party/vicehook/NOTICE.md`.
- [Bogdy Menu](https://github.com/ByBogdy/bogdy-menu) by ByBogdy, MIT, see `third_party/bogdy-menu-LICENSE`. The other projects and people behind its features are in `third_party/bogdy-menu-NOTICE.txt` and in Settings > About.
- Places of the VIce Codex guide: Open GTA 6 Map and gtadb.org, CC BY 4.0, adapted, see `third_party/leonida-map-LICENSE`.

No game code or assets are included. Not affiliated with Rockstar Games or Take-Two Interactive.
