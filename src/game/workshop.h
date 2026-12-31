// A oficina: pintura e peças do veículo do jogador, e os veículos guardados. Só dentro da fibra de trabalho.
#pragma once
#include <optional>

#include "game/models.h"
#include "game/saved.h"
#include "game/vehicles.h"

namespace vicemenu {

struct PartModel { uint32_t part; const char* name; };
Span<PartModel> rims();
Span<PartModel> tints();
Span<PartModel> neons();

enum class WorkResult { Done, NoVehicle, OldHook, Refused };

WorkResult paint(int slot, uint32_t rgb);  // 1: a carroceria
WorkResult fitPart(uint32_t part);
WorkResult setNeon(int index);         // -1: nenhum
WorkResult setEngine(int level);       // 0 a 4; 0 é o de fábrica
WorkResult setGearbox(int level);      // 0 a 3
WorkResult setSuspension(int height);  // -30 a 30; 0 é a de fábrica
WorkResult armour();
WorkResult restoreStock();  // como o veículo estava antes da primeira peça posta aqui

std::optional<SavedSet> copyVehicle();
void dress(Vehicle vehicle, const SavedSet& saved);  // deixa o veículo com as peças guardadas

}  // namespace vicemenu
