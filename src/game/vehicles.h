// Cria, conserta e apaga veículos. Só dentro da fibra de trabalho.
#pragma once
#include <cstdint>
#include <string>

#include "main.h"

namespace vicemenu {

enum class VehicleResult { Done, NoPlayer, Refused, NoVehicle, Occupied };

struct SpawnOptions {
    std::string plate;     // vazia: a que o jogo der
    bool inside = true;    // já entrar nele
    bool replace = true;   // apagar o último que o menu criou
    float distance = 6;    // metros à frente
    bool clean = true;     // sem rastreador nem queixa de roubo
};

Vehicle vehicleOf(Ped ped);  // o que a pessoa está usando, ou nenhum
enum class VehicleTrick { OpenDoors, ShutDoors, Lock, Unlock, SirenOn, SirenOff, EngineOn, EngineOff, FixTires, Fuel, Eject, Explode, Delete };
VehicleResult vehicleTrick(VehicleTrick trick);
VehicleResult tuneVehicle(double speed, double grip, double brakes);  // vezes o normal do modelo

Vehicle currentVehicle();     // o de agora ou o último que o jogador dirigiu
void removeTrackers(Vehicle vehicle);
void armourVehicle(Vehicle vehicle);  // pneus à prova de bala, carroceria e eixos reforçados

class Vehicles {
public:
    VehicleResult create(uint64_t model, const SpawnOptions& options);
    Vehicle last() const { return last_; }
    VehicleResult repair();
    VehicleResult removeLast();
    VehicleResult clean();
    VehicleResult flip();
    VehicleResult boost();
    void watch(double now);  // o jogo pode pôr as peças de um carro novo alguns quadros depois

private:
    Vehicle last_, toClean_;
    double cleanUntil_ = 0;
};

}  // namespace vicemenu
