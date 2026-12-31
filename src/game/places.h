// Os lugares que o jogador salvou, em VIceMenu\places.ini. Não depende do jogo.
#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace vicemenu {

struct Place { int number; float x, y, z, heading; };

std::vector<Place> readPlaces(std::string_view text);  // uma linha estragada é ignorada
std::string writePlaces(const std::vector<Place>& places);
int nextPlaceNumber(const std::vector<Place>& places);

}  // namespace vicemenu
