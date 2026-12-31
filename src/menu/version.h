// Bogdy Menu - version information. Bump these for every build you hand out, and add a CHANGELOG.md entry.
// src/bogdymenu.rc includes this file too (0.12.0): the version info Windows shows for BogdyMenu.asi comes from here.
#ifndef RC_INVOKED  // the resource compiler reads only the #defines
#pragma once
#endif

#define MENU_NAME           "Bogdy Menu"
#include "../core/version.h"  // VIceMenu: a versão é a do projeto
#define MENU_VERSION_MAJOR  VICEMENU_VERSION_MAJOR
#define MENU_VERSION_MINOR  VICEMENU_VERSION_MINOR
#define MENU_VERSION_PATCH  VICEMENU_VERSION_PATCH
#define MENU_VERSION_TAG    ""
#define MENU_VERSION_STRING VICEMENU_VERSION

// The one game build every address-free native id in this plugin was checked against.
#define MENU_GAME_BUILD     1794606036u      // Xbox Series 1.0.2.1 (game_scarlett_master.exe PE timestamp)
#define MENU_GAME_BUILD_STR "Xbox Series 1.0.2.1"
