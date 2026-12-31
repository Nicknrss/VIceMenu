#include "input/input.h"

#include <windows.h>

namespace vicemenu {

namespace {

constexpr double kFirstRepeat = 0.38;
constexpr double kRepeat = 0.09;
constexpr double kFastRepeat = 0.045;
constexpr double kFastAfter = 1.6;
// Com o console do ViceHook aberto, o aviso de tecla solta pode se perder. Sem limite, o menu andaria sozinho.
constexpr double kGiveUp = 12.0;
constexpr size_t kMaxQueue = 16;

struct NavKey { int vk; Nav nav; };
constexpr NavKey kNavKeys[] = {
    // O ViceHook só tira do jogo o direcional, A e B: o menu não usa outros botões do controle.
    {VK_GAMEPAD_DPAD_UP, Nav::Up},
    {VK_GAMEPAD_DPAD_DOWN, Nav::Down},
    {VK_GAMEPAD_DPAD_LEFT, Nav::Left},
    {VK_GAMEPAD_DPAD_RIGHT, Nav::Right},
    {VK_GAMEPAD_A, Nav::Accept},
    {VK_GAMEPAD_B, Nav::Back},
    {VK_UP, Nav::Up},
    {VK_DOWN, Nav::Down},
    {VK_LEFT, Nav::Left},
    {VK_RIGHT, Nav::Right},
    {VK_RETURN, Nav::Accept},
    {VK_BACK, Nav::Back},
    {VK_NUMPAD8, Nav::Up},
    {VK_NUMPAD2, Nav::Down},
    {VK_NUMPAD4, Nav::Left},
    {VK_NUMPAD6, Nav::Right},
    {VK_NUMPAD5, Nav::Accept},
    {VK_NUMPAD0, Nav::Back},
    {VK_MULTIPLY, Nav::Mark},
    {'F', Nav::Mark},
};

}  // namespace

void Input::onKey(int vk, bool up, bool alt, double now) {
    if (vk <= 0 || vk > 255) return;
    const uint32_t button = padButtonOf(vk);
    if (up) {
        down_.reset(vk);
        pad_ &= ~button;
        if (vk == heldKey_) heldKey_ = 0;
        return;
    }
    if (down_.test(vk)) return;
    down_.set(vk);
    pad_ |= button;

    // O atalho pede exatamente os botões dele: um a mais (mirar, por exemplo) é comando do jogo.
    if ((button && pad_ == shortcut_.buttons) || (vk == menuKey_ && !alt)) {
        usingPad_ = button != 0;
        clear();
        toggle_ = true;
        return;
    }
    for (const NavKey& key : kNavKeys) {
        if (key.vk != vk) continue;
        usingPad_ = button != 0;
        if (queue_.size() < kMaxQueue) queue_.push_back({key.nav, 0});
        heldKey_ = key.nav == Nav::Accept || key.nav == Nav::Back || key.nav == Nav::Mark ? 0 : vk;
        heldNav_ = key.nav;
        heldCount_ = 0;
        heldSince_ = now;
        nextRepeat_ = now + kFirstRepeat;
        return;
    }
}

void Input::update(double now) {
    if (!heldKey_ || now < nextRepeat_) return;
    if (now - heldSince_ > kGiveUp) {
        heldKey_ = 0;
        return;
    }
    if (queue_.size() < kMaxQueue) queue_.push_back({heldNav_, ++heldCount_});
    // Conta a partir de agora: depois de um engasgo do jogo, o menu não dispara as repetições atrasadas.
    nextRepeat_ = now + (now - heldSince_ > kFastAfter ? kFastRepeat : kRepeat);
}

bool Input::takeToggle() {
    const bool was = toggle_;
    toggle_ = false;
    return was;
}

bool Input::next(NavEvent& out) {
    if (queue_.empty()) return false;
    out = queue_.front();
    queue_.pop_front();
    return true;
}

void Input::clear() {
    queue_.clear();
    heldKey_ = 0;
}

bool Input::menuKeysHeld() const {
    if (menuKey_ > 0 && menuKey_ < 256 && down_.test(menuKey_)) return true;
    for (const NavKey& key : kNavKeys)
        if (down_.test(key.vk)) return true;
    return false;
}

}  // namespace vicemenu
