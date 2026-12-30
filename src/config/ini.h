// Linhas "chave=valor". Guarda o arquivo como veio: comentários, ordem e chaves de outros programas (do
// VIceStation e do menu antigo) sobrevivem a uma gravação nossa.
#pragma once
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace vicemenu {

std::string_view trim(std::string_view text);
std::string lower(std::string_view text);  // só ASCII

class IniFile {
public:
    static IniFile parse(std::string_view text);

    std::optional<std::string> get(std::string_view key) const;  // a primeira ocorrência vale, como no VIceStation
    void set(std::string_view key, std::string_view value);
    std::string text() const;

private:
    std::vector<std::string> lines_;
    std::string newline_ = "\n";
};

}  // namespace vicemenu
