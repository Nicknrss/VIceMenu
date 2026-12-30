// Liga e desliga o VIceMenu num port, sem o VIceStation. Só mexe na pasta de mods e desfaz o que fez.
#pragma once
#include <filesystem>
#include <string>
#include <vector>

#include "app/ports.h"

namespace vicemenu {

struct PackageFile {
    std::wstring name;  // caminho relativo à pasta de mods, com "\"
    std::string bytes;
};
using Package = std::vector<PackageFile>;

enum class PortState {
    Off,
    On,
    Outdated,  // ligado, com outra versão do menu
    Managed,   // o VIceStation cuida do menu deste port
    Missing,   // a pasta do port sumiu
};

enum class InstallResult { Ok, Managed, Missing, WriteFailed };

PortState portState(const Port& port, const Package& package);
InstallResult turnOn(const Port& port, const Package& package);
InstallResult turnOff(const Port& port, const Package& package);  // as opções do jogador ficam

// O atalho do controle em vigor no port, para mostrar na janela.
std::string portPad(const Port& port);

}  // namespace vicemenu
