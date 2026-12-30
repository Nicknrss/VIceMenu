// Largura dos textos. O drawText do ViceHook não a informa; ele desenha com DirectWrite em Segoe UI semibold, e
// medir com a mesma fonte dá o mesmo resultado.
#pragma once
#include <string>
#include <unordered_map>

struct IDWriteFactory;
struct IDWriteTextFormat;

namespace vicemenu {

class TextMetrics {
public:
    TextMetrics();
    ~TextMetrics();
    TextMetrics(const TextMetrics&) = delete;
    TextMetrics& operator=(const TextMetrics&) = delete;

    float width(const std::string& utf8, float size);

private:
    IDWriteFactory* factory_ = nullptr;
    IDWriteTextFormat* format_ = nullptr;
    std::unordered_map<std::string, float> cache_;  // para fonte de tamanho 1
};

std::wstring widen(const std::string& utf8);
std::string narrow(const std::wstring& text);

}  // namespace vicemenu
