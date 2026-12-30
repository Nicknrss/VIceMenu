#include "input/shortcut.h"

#include <windows.h>

#include "config/ini.h"

namespace vicemenu {

namespace {

struct Button { const char* name; int vk; };
constexpr Button kButtons[] = {
    {"LB", VK_GAMEPAD_LEFT_SHOULDER},
    {"RB", VK_GAMEPAD_RIGHT_SHOULDER},
    {"LT", VK_GAMEPAD_LEFT_TRIGGER},
    {"RT", VK_GAMEPAD_RIGHT_TRIGGER},
    {"LS", VK_GAMEPAD_LEFT_THUMBSTICK_BUTTON},
    {"RS", VK_GAMEPAD_RIGHT_THUMBSTICK_BUTTON},
    {"View", VK_GAMEPAD_VIEW},
    {"Menu", VK_GAMEPAD_MENU},
    {"A", VK_GAMEPAD_A},
    {"B", VK_GAMEPAD_B},
    {"X", VK_GAMEPAD_X},
    {"Y", VK_GAMEPAD_Y},
    {"Up", VK_GAMEPAD_DPAD_UP},
    {"Down", VK_GAMEPAD_DPAD_DOWN},
    {"Left", VK_GAMEPAD_DPAD_LEFT},
    {"Right", VK_GAMEPAD_DPAD_RIGHT},
};
constexpr int kButtonCount = static_cast<int>(sizeof(kButtons) / sizeof(kButtons[0]));

}  // namespace

std::string Shortcut::text() const {
    std::string out;
    for (int i = 0; i < kButtonCount; i++) {
        if (!(buttons & (1u << i))) continue;
        if (!out.empty()) out += '+';
        out += kButtons[i].name;
    }
    return out;
}

std::optional<Shortcut> Shortcut::parse(std::string_view text) {
    if (lower(trim(text)) == "auto") return Shortcut{};
    Shortcut out{0};
    int count = 0;
    for (;;) {
        const size_t plus = text.find('+');
        const std::string name = lower(trim(text.substr(0, plus)));
        uint32_t bit = 0;
        for (int i = 0; i < kButtonCount; i++)
            if (lower(kButtons[i].name) == name) bit = 1u << i;
        if (!bit || (out.buttons & bit)) return std::nullopt;
        out.buttons |= bit;
        count++;
        if (plus == std::string_view::npos) break;
        text.remove_prefix(plus + 1);
    }
    if (count < 2 || count > 3) return std::nullopt;
    return out;
}

uint32_t padButtonOf(int vk) {
    for (int i = 0; i < kButtonCount; i++)
        if (kButtons[i].vk == vk) return 1u << i;
    return 0;
}

int defaultMenuKey(std::string_view exeName) {
    const std::string name = lower(exeName);
    for (const char* bogdy : {"victory-amd.exe", "victory-nvidia.exe", "bogdy-native.exe"})
        if (name == bogdy) return VK_F2;
    return VK_F4;
}

int parseMenuKey(std::string_view name) {
    const std::string wanted = lower(trim(name));
    for (int vk = VK_F1; vk <= VK_F12; vk++)
        if (lower(menuKeyName(vk)) == wanted) return vk;
    return 0;
}

std::string menuKeyName(int vk) {
    return vk >= VK_F1 && vk <= VK_F12 ? "F" + std::to_string(vk - VK_F1 + 1) : std::string();
}

}  // namespace vicemenu
