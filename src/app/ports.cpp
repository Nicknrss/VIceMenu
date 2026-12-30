#include "app/ports.h"

#include "config/ini.h"
#include "ui/text_metrics.h"

namespace vicemenu {

namespace fs = std::filesystem;

namespace {

bool has(const fs::path& path) {
    std::error_code error;
    return fs::is_regular_file(path, error);
}

std::optional<Port> portAt(const fs::path& root) {
    // Os motores nativos geram uma cópia do executável em "native", mas os mods ficam na pasta de cima.
    if (lower(narrow(root.filename().wstring())) == "native") return std::nullopt;
    const bool moreBetter = has(root / "larp-launcher.exe") && (has(root / "bin" / "version.json") || has(root / "release-manifest.json"));
    const struct { const char* name; const char* folder; const char* exe; } known[] = {
        {"Clancy", "bin", "clancy.exe"},
        {"VIctory Bogdy", "", "victory-amd.exe"},
        {"VIctory Bogdy", "", "victory-nvidia.exe"},
        {moreBetter ? "LARP More Better" : "LARP City", "bin", "larp.exe"},
        {"LARP More Better", "", "larp.exe"},
        {"Suspect", "", "suspect-native.exe"},
        {"Suspect", "", "suspect-classic.exe"},
        {"Suspect", "", "victory-suspect.exe"},
        {"Tequila", "", "tequila.exe"},
        {"Vodka Continued", "", "vodka-continued.exe"},
        {"Vodka Continued", "", "vodka.exe"},
    };
    for (const auto& port : known) {
        // O larp.exe solto numa pasta "bin" é o de um port da pasta de cima.
        if (!*port.folder && !strcmp(port.exe, "larp.exe") && !moreBetter) continue;
        const fs::path dir = *port.folder ? root / port.folder : root;
        if (has(dir / port.exe)) return Port{port.name, root, dir / "mods", port.exe};
    }
    return std::nullopt;
}

}  // namespace

std::optional<Port> findPort(const fs::path& picked) {
    fs::path dir = picked.lexically_normal();
    if (!dir.has_filename()) dir = dir.parent_path();
    for (int up = 0; up < 3 && !dir.empty(); up++) {
        if (auto port = portAt(dir)) return port;
        const std::string name = lower(narrow(dir.filename().wstring()));
        if (name != "bin" && name != "mods" && name != "native") break;
        dir = dir.parent_path();
    }
    return std::nullopt;
}

}  // namespace vicemenu
