// Controles do ViceHook simulado, exportados por ele além das funções do SDK.
#pragma once
#include <windows.h>

using SimKey = void (*)(int vk, BOOL down);
using SimFrame = void (*)();
using SimCallCount = int (*)();
using SimSnapshot = BOOL (*)(const wchar_t* path, int w, int h);
using SimBlocked = unsigned (*)();
// O mundo de mentira: a chave do modelo do jogador, os veículos que existem e o que o próximo pedido faz.
using SimPlayerModel = unsigned long long (*)();
using SimVehicles = int (*)();
using SimSet = void (*)(int what, int value);
using SimGet = int (*)(int what);
enum SimFlag { kSimRefuse, kSimStorySwap, kSimSeat, kSimWaypoint, kSimStars, kSimMaxStars, kSimHonorJason, kSimHonorLucia,
               kSimInvincible, kSimWallet, kSimTrackersOff, kSimWeapons, kSimHeight,
               kSimParts, kSimPaint, kSimObjects, kSimPeopleShown, kSimExplosions, kSimShooting, kSimGravity, kSimSavesHeld, kSimWorn, kSimPlateLength, kSimTopSpeed, kSimNoGround, kSimBreaksJason, kSimWater };
using SimHasText = BOOL (*)(const char* utf8);
