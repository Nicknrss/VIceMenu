// QR Code versão 3, nível L: 29 por 29, até 53 bytes. Basta para o endereço do controle pelo celular.
#pragma once
#include <array>
#include <string>

namespace vicemenu {

constexpr int kQrSize = 29;
using Qr = std::array<std::array<bool, kQrSize>, kQrSize>;  // [linha][coluna], true é preto
bool makeQr(const std::string& text, Qr& out);              // false se o texto não couber

}  // namespace vicemenu
