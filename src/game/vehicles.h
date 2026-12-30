// Cria, conserta e apaga veículos. Só dentro da fibra de trabalho.
#pragma once
#include <cstdint>

#include "main.h"

namespace vicemenu {

enum class VehicleResult { Done, NoPlayer, Refused, NoVehicle, Occupied };

struct SpawnOptions {
    bool inside = true;    // já entrar nele
    bool replace = true;   // apagar o último que o menu criou
    float distance = 6;    // metros à frente
};

class Vehicles {
public:
    VehicleResult create(uint64_t model, const SpawnOptions& options);
    VehicleResult repair();
    VehicleResult removeLast();

private:
    Vehicle last_;
};

}  // namespace vicemenu
