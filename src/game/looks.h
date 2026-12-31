// O visual de uma pessoa, peça por peça. Só dentro da fibra de trabalho.
#pragma once
#include <optional>
#include <vector>

#include "game/saved.h"
#include "main.h"

namespace vicemenu {

struct WornPiece { uint32_t item, category; };
std::vector<WornPiece> wornPieces(Ped ped);
bool takeOff(Ped ped, uint32_t item);

// Três números por peça: a chave de 12 bytes do jogo.
std::optional<SavedSet> copyLook(Ped ped);
int wearLook(Ped ped, const SavedSet& look);  // quantas peças ficaram; -1 num ViceHook antigo

bool playClip(Ped ped, const char* folderAndClip);  // "pasta|animação", repetindo

}  // namespace vicemenu
