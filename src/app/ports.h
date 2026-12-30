// Reconhece a pasta de um port do VIceStation e acha a pasta de mods dele.
#pragma once
#include <filesystem>
#include <optional>
#include <string>

namespace vicemenu {

struct Port {
    std::string name;                // "Tequila", "Clancy"...
    std::filesystem::path root;      // pasta do port
    std::filesystem::path modsDir;   // "mods" ao lado do executável
    std::string exe;
};

// Aceita a pasta do port ou uma de dentro dela (bin, mods, native).
std::optional<Port> findPort(const std::filesystem::path& picked);

}  // namespace vicemenu
