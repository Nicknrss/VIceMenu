// Leva o jogador, e o veículo em que ele está, a outro lugar. Só dentro da fibra de trabalho.
#pragma once
#include <optional>

#include "game/places.h"

namespace vicemenu {

enum class TeleportResult { Done, NoPlayer, NoWaypoint, NoGround, NoReturn };

class Teleport {
public:
    std::optional<Place> here() const;  // também na fibra do menu
    TeleportResult toWaypoint();
    TeleportResult toSpot(float x, float y);  // a altura é procurada lá
    TeleportResult to(const Place& place);
    TeleportResult back();  // onde estava antes do último teleporte
    TeleportResult forward(float metres);

private:
    std::optional<Place> before_;
};

}  // namespace vicemenu
