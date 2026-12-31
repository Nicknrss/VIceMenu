// Leva o jogador, e o veículo em que ele está, a outro lugar. Só dentro da fibra de trabalho, menos `here` e `fell`.
#pragma once
#include <optional>

#include "game/places.h"
#include "main.h"

namespace vicemenu {

enum class TeleportResult { Done, NoPlayer, NoWaypoint, NoGround, NoReturn };

class Teleport {
public:
    float above = 0;  // metros acima da superfície, quando a altura é procurada

    std::optional<Place> here() const;
    TeleportResult toWaypoint();
    TeleportResult toSpot(float x, float y, float hint = 0);  // em cima do que houver lá: telhado, ponte, rua, água
    TeleportResult to(const Place& place);
    TeleportResult back();  // onde estava antes do último teleporte
    TeleportResult forward(float metres);

    bool fell();              // atravessou o chão logo depois de chegar? Então falta um rescue()
    TeleportResult rescue();  // põe de volta em cima; se não adiantar, leva para onde estava

private:
    struct Guard {
        Entity entity;
        Vector3 at{};     // onde fica em pé
        float floor = 0;  // abaixo disto, atravessou
        Place home;
        ULONGLONG until = 0;
        int tries = 0;
    };
    void guard(Entity entity, Vector3 at, float floor, const Place& home);

    std::optional<Place> before_;
    std::optional<Guard> guard_;
};

}  // namespace vicemenu
