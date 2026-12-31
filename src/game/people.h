// Pessoas, animais e objetos que o jogador põe no mundo, e os seguranças dele. Só dentro da fibra de trabalho.
#pragma once
#include <cstdint>
#include <vector>

#include "game/saved.h"
#include "main.h"

namespace vicemenu {

enum class PeopleResult { Done, NoPlayer, Refused, Full, Nobody, NoVehicle, NoWaypoint };
enum class Order { Follow, Stay, Attack, Wander, Flee, HandsUp, Fight };

enum class ChosenAct { Heal, Kill, Freeze, Clone, Bring, GoTo, Recruit, Delete, Attack, HandsUp };

class People {
public:
    PeopleResult create(uint64_t model, bool guard, uint32_t weapon);  // guard: anda com o jogador e o defende
    PeopleResult recruitNearest();
    PeopleResult order(Order order);  // para todos os que o menu criou
    PeopleResult remove(bool guards);
    int guards() const { return static_cast<int>(guards_.size()); }
    int others() const { return static_cast<int>(others_.size()); }
    void tick(double now);  // um segurança que ficou para trás corre até o jogador

    PeopleResult placeObject(uint64_t model);
    PeopleResult moveObject(float ahead, float up, float turn);  // o último colocado
    PeopleResult holdObject(bool held);                          // preso ao jogador
    PeopleResult removeObject(bool all);
    SavedSet copyObjects() const;                 // seis números por objeto: modelo, lugar e direção
    PeopleResult placeAll(const SavedSet& scene);
    int objects() const { return static_cast<int>(objects_.size()); }

    // O inspetor: uma pessoa escolhida, na mira ou a mais perto
    PeopleResult choose(bool aimed);
    Ped chosen() const { return chosen_; }
    PeopleResult toChosen(ChosenAct act);
    PeopleResult createDressed(const SavedSet& look);

private:
    PeopleResult enlist(Ped ped, uint32_t weapon);
    void forgetGone();

    std::vector<Ped> guards_, others_, running_;
    std::vector<Object> objects_;
    Ped chosen_;
    bool chosenFrozen_ = false;
    double nextLook_ = 0, attackUntil_ = 0;
    bool staying_ = false;
};

// Piloto automático do veículo em que o jogador está
PeopleResult driveToWaypoint(float speed);
PeopleResult driveAround(float speed);
PeopleResult stopDriving();
PeopleResult playScenario(uint32_t scenario);  // 0: para
PeopleResult saveOutfit();                    // guarda a roupa de agora até o jogo fechar
PeopleResult wearOutfit(bool nearestPerson);  // a guardada, ou a da pessoa mais perto

}  // namespace vicemenu
