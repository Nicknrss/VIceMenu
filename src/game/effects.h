// Mantém, quadro a quadro, o que o jogador ligou, e desfaz ao desligar. Numa fibra só dela: continua valendo enquanto um
// trabalho espera o jogo.
#pragma once
#include "config/cheats.h"
#include "main.h"

namespace vicemenu {

class Effects {
public:
    // `swapped`: o jogador está com outro modelo, e o personagem dele, guardado, não pode ser mexido.
    void tick(const Cheats& want, double now, bool swapped);

private:
    void player(const Cheats& want, double now, bool swapped);
    void law(const Cheats& want);
    void vehicle(const Cheats& want, double now);
    void world(const Cheats& want);

    Cheats was_;
    Ped ped_;
    Vehicle vehicle_;
    double jumpUntil_ = 0, lawAt_ = 0, vitalsAt_ = 0, cleanAt_ = 0;
    int maxWanted_ = 5;
    bool jumping_ = false;
};

// Ações de uma vez só, em qualquer fibra
void healPlayer();
void cleanPlayer();
void setWanted(int level);
int wantedLevel();
void setClockHour(int hour);
int clockHour();
void setWeather(const char* type);  // nullptr: o jogo volta a decidir
void skipSong();

}  // namespace vicemenu
