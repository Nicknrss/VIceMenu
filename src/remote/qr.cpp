#include "remote/qr.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace vicemenu {

namespace {

constexpr int kData = 55, kCheck = 15;  // códigos da versão 3-L, num bloco só

uint8_t times(uint8_t a, uint8_t b) {  // no corpo de 256 elementos do QR (0x11D)
    int out = 0;
    for (int i = 7; i >= 0; i--) {
        out = (out << 1) ^ ((out >> 7) * 0x11D);
        out ^= ((b >> i) & 1) * a;
    }
    return static_cast<uint8_t>(out);
}

std::vector<uint8_t> checkBytes(const std::vector<uint8_t>& data) {
    std::vector<uint8_t> divisor(kCheck, 0);
    divisor.back() = 1;
    uint8_t root = 1;
    for (int i = 0; i < kCheck; i++) {
        for (int j = 0; j < kCheck; j++) {
            divisor[j] = times(divisor[j], root);
            if (j + 1 < kCheck) divisor[j] ^= divisor[j + 1];
        }
        root = times(root, 2);
    }
    std::vector<uint8_t> rest(kCheck, 0);
    for (const uint8_t byte : data) {
        const uint8_t factor = byte ^ rest.front();
        rest.erase(rest.begin());
        rest.push_back(0);
        for (int j = 0; j < kCheck; j++) rest[j] ^= times(divisor[j], factor);
    }
    return rest;
}

}  // namespace

bool makeQr(const std::string& text, Qr& out) {
    if (text.size() > 53) return false;
    std::vector<bool> bits;
    const auto put = [&bits](uint32_t value, int count) {
        for (int i = count - 1; i >= 0; i--) bits.push_back((value >> i) & 1);
    };
    put(4, 4);  // modo de bytes
    put(static_cast<uint32_t>(text.size()), 8);
    for (const char c : text) put(static_cast<uint8_t>(c), 8);
    put(0, 4);
    std::vector<uint8_t> bytes((bits.size() + 7) / 8, 0);
    for (size_t i = 0; i < bits.size(); i++) bytes[i / 8] |= static_cast<uint8_t>(bits[i] << (7 - i % 8));
    for (uint8_t fill = 0xEC; bytes.size() < kData; fill ^= 0xEC ^ 0x11) bytes.push_back(fill);
    const std::vector<uint8_t> check = checkBytes(bytes);
    bytes.insert(bytes.end(), check.begin(), check.end());

    Qr used{};
    out = {};
    const auto set = [&](int row, int column, bool dark) {
        if (row < 0 || column < 0 || row >= kQrSize || column >= kQrSize) return;
        out[row][column] = dark;
        used[row][column] = true;
    };
    for (int i = 0; i < kQrSize; i++) {
        set(6, i, i % 2 == 0);
        set(i, 6, i % 2 == 0);
    }
    const auto square = [&](int row, int column, int reach) {  // anéis em volta de um centro
        for (int r = -reach; r <= reach; r++)
            for (int c = -reach; c <= reach; c++) {
                const int ring = std::max(r < 0 ? -r : r, c < 0 ? -c : c);
                set(row + r, column + c, reach == 4 ? ring != 2 && ring != 4 : ring != 1);
            }
    };
    square(3, 3, 4);
    square(3, kQrSize - 4, 4);
    square(kQrSize - 4, 3, 4);
    square(22, 22, 2);

    // Nível L (01) e máscara 0, com a correção BCH e o XOR que a norma pede
    const uint32_t format = 1u << 3;
    uint32_t rest = format;
    for (int i = 0; i < 10; i++) rest = (rest << 1) ^ ((rest >> 9) * 0x537);
    const uint32_t word = (format << 10 | rest) ^ 0x5412;
    const auto bit = [word](int i) { return ((word >> i) & 1) != 0; };
    for (int i = 0; i < 6; i++) set(i, 8, bit(i));
    set(7, 8, bit(6));
    set(8, 8, bit(7));
    set(8, 7, bit(8));
    for (int i = 9; i < 15; i++) set(8, 14 - i, bit(i));
    for (int i = 0; i < 8; i++) set(8, kQrSize - 1 - i, bit(i));
    for (int i = 8; i < 15; i++) set(kQrSize - 15 + i, 8, bit(i));
    set(kQrSize - 8, 8, true);

    size_t at = 0;
    for (int right = kQrSize - 1; right >= 1; right -= 2) {
        if (right == 6) right = 5;
        for (int step = 0; step < kQrSize; step++)
            for (int j = 0; j < 2; j++) {
                const int column = right - j;
                const bool up = ((right + 1) & 2) == 0;
                const int row = up ? kQrSize - 1 - step : step;
                if (used[row][column]) continue;
                bool dark = at < bytes.size() * 8 && ((bytes[at / 8] >> (7 - at % 8)) & 1);
                at++;
                if ((row + column) % 2 == 0) dark = !dark;
                out[row][column] = dark;
            }
    }
    return true;
}

}  // namespace vicemenu
