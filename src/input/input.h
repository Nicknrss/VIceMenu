// Teclado e controle viram comandos do menu. O ViceHook só avisa quando uma tecla desce ou sobe: a repetição ao
// segurar é feita aqui. Sem dependência do ViceHook; o tempo vem de fora, em segundos.
#pragma once
#include <bitset>
#include <deque>

#include "input/shortcut.h"

namespace vicemenu {

enum class Nav { Up, Down, Left, Right, Accept, Back, Mark };  // Mark: pôr ou tirar dos favoritos

struct NavEvent {
    Nav nav;
    int repeat = 0;  // 0 no toque; 1, 2, 3... enquanto a tecla fica segurada
};

class Input {
public:
    void setShortcut(Shortcut shortcut) { shortcut_ = shortcut; }
    void setMenuKey(int vk) { menuKey_ = vk; }

    void onKey(int vk, bool up, bool alt, double now);
    // Gera as repetições que venceram até agora. Chamar uma vez por quadro.
    void update(double now);

    bool takeToggle();  // o atalho foi apertado desde a última chamada
    bool next(NavEvent& out);
    void clear();  // esquece o que está na fila e para a repetição (o menu abriu ou fechou)

    bool usingPad() const { return usingPad_; }
    // Alguma tecla do menu ainda está apertada? Ao fechar, o jogo só recebe os comandos depois que ela for solta.
    bool menuKeysHeld() const;

private:
    Shortcut shortcut_;
    int menuKey_ = 0;
    std::bitset<256> down_;
    uint32_t pad_ = 0;
    bool usingPad_ = false;
    bool toggle_ = false;
    std::deque<NavEvent> queue_;

    int heldKey_ = 0;
    Nav heldNav_ = Nav::Up;
    int heldCount_ = 0;
    double heldSince_ = 0, nextRepeat_ = 0;
};

}  // namespace vicemenu
