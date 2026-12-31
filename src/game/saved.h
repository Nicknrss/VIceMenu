// O que o jogador guardou: veículos (modelo e peças) e conjuntos de armas. Não depende do jogo.
#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace vicemenu {

// Uma linha por item: número=modelo:peça,peça,... em hexadecimal. Num conjunto de armas, o modelo é 0.
struct SavedSet { int number; uint64_t model; std::vector<uint32_t> ids; };

std::vector<SavedSet> readSets(std::string_view text);  // uma linha estragada é ignorada
std::string writeSets(const std::vector<SavedSet>& sets);
int nextSetNumber(const std::vector<SavedSet>& sets);

}  // namespace vicemenu
