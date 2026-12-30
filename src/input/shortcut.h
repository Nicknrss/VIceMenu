// O atalho do controle: 2 ou 3 botões, com os nomes e a ordem do contrato (docs/INTEGRACAO.md).
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace vicemenu {

// Um bit por botão, na ordem do contrato.
enum PadButton : uint32_t {
    PadLB = 1u << 0, PadRB = 1u << 1, PadLT = 1u << 2, PadRT = 1u << 3,
    PadLS = 1u << 4, PadRS = 1u << 5, PadView = 1u << 6, PadMenu = 1u << 7,
    PadA = 1u << 8, PadB = 1u << 9, PadX = 1u << 10, PadY = 1u << 11,
    PadUp = 1u << 12, PadDown = 1u << 13, PadLeft = 1u << 14, PadRight = 1u << 15,
};

struct Shortcut {
    uint32_t buttons = PadRB | PadDown;  // o padrão, RB+Down

    std::string text() const;
    // nullopt quando não é um atalho válido; "auto" é o padrão.
    static std::optional<Shortcut> parse(std::string_view text);
};

// Botão de uma tecla VK_GAMEPAD_*, ou 0.
uint32_t padButtonOf(int vk);

// Tecla que abre o menu no port deste executável: F2 no VIctory Bogdy, F4 nos outros.
int defaultMenuKey(std::string_view exeName);

// "F1" a "F12", os únicos nomes aceitos no arquivo por enquanto; 0 se não for um deles.
int parseMenuKey(std::string_view name);
std::string menuKeyName(int vk);

}  // namespace vicemenu
