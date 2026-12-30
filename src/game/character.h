// Troca o personagem do jogador por outro modelo, e volta. Só dentro da fibra de trabalho.
#pragma once
#include <cstdint>

#include "main.h"

namespace vicemenu {

enum class SwapResult { Done, NoPlayer, InVehicle, Refused, NotSwapped, OwnGone };

class Character {
public:
    Character();  // recupera o personagem guardado antes de um recarregamento dos plugins
    SwapResult become(uint64_t model);
    SwapResult goBack();
    bool changed() const { return own_.valid(); }
    // De tempos em tempos: uma missão ou um save carregado troca o jogador por conta própria.
    void watch();

private:
    void remember();
    void forget();

    Ped own_, model_;
};

}  // namespace vicemenu
