#include "app/install.h"

#include <windows.h>

#include "config/ini.h"
#include "core/files.h"
#include "input/shortcut.h"

namespace vicemenu {

namespace fs = std::filesystem;

namespace {

constexpr const wchar_t* kAsi = L"VIceMenu.asi";
constexpr const wchar_t* kHook = L"ViceHook.dll";
constexpr const wchar_t* kHookBackup = L"ViceHook.dll.before-vicemenu";
constexpr const wchar_t* kBogdy = L"BogdyMenu.asi";
constexpr const wchar_t* kBogdyOff = L"BogdyMenu.asi.off";
// O que esta instalação fez, para desfazer só isso ao desligar.
constexpr const wchar_t* kNotes = L"VIceMenu\\.vicemenu-app";
// Escrito pelo VIceStation quando é ele que cuida do menu.
constexpr const wchar_t* kStationMark = L"VIceMenu\\.vicestation";

bool present(const fs::path& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; }

const std::string* fileOf(const Package& package, const wchar_t* name) {
    for (const PackageFile& file : package)
        if (file.name == name) return &file.bytes;
    return nullptr;
}

bool same(const fs::path& path, const std::string* bytes) {
    std::string current;
    return bytes && readFile(path, current) == ReadResult::Ok && current == *bytes;
}

bool moveOver(const fs::path& from, const fs::path& to) { return MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING) != FALSE; }

bool erase(const fs::path& path) { return DeleteFileW(path.c_str()) || GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_PATH_NOT_FOUND; }

// Um ViceHook já instalado, de outro mod, fica se tiver tudo o que o menu usa: pode ser mais novo que o nosso.
bool hookServes(const fs::path& path) {
    HMODULE module = LoadLibraryExW(path.c_str(), nullptr, DONT_RESOLVE_DLL_REFERENCES);  // não roda o DllMain
    if (!module) return false;
    bool all = true;
    for (const char* name : {"scriptRegister", "scriptUnregister", "scriptWait", "nativeInit", "nativePush64", "nativeCall", "nativeExists",
                             "keyboardHandlerRegister", "keyboardHandlerUnregister", "blockGameInput", "drawRect", "drawText", "createTexture",
                             "drawImage", "spawnObject", "spawnVehicle", "spawnPed", "getGameVersion", "logLine",
                             // sem estas, dinheiro, armas, oficina e gravidade não funcionam
                             "moneyAdd", "giveWeapon", "addVehiclePart", "outfitApply", "raycast", "holdGameSaves", "gravitySet"})
        all = all && GetProcAddress(module, name);
    FreeLibrary(module);
    return all;
}

bool otherPlugins(const fs::path& mods) {
    std::error_code error;
    for (const auto& entry : fs::directory_iterator(mods, error)) {
        const std::wstring extension = entry.path().extension().wstring();
        if (!_wcsicmp(extension.c_str(), L".asi") && _wcsicmp(entry.path().filename().c_str(), kAsi)) return true;
    }
    return false;
}

bool managed(const Port& port) { return present(port.modsDir / kStationMark) && present(port.modsDir / kAsi); }

IniFile notesOf(const Port& port) {
    std::string text;
    readFile(port.modsDir / kNotes, text);
    return IniFile::parse(text);
}

}  // namespace

PortState portState(const Port& port, const Package& package) {
    if (!present(port.modsDir.parent_path())) return PortState::Missing;
    if (managed(port)) return PortState::Managed;
    if (!present(port.modsDir / kAsi) || !present(port.modsDir / kHook)) return PortState::Off;
    return same(port.modsDir / kAsi, fileOf(package, kAsi)) ? PortState::On : PortState::Outdated;
}

namespace {

InstallResult install(const Port& port, const Package& package) {
    const fs::path& mods = port.modsDir;
    IniFile notes = notesOf(port);
    auto note = [&](const char* key) {
        notes.set(key, "1");
        return writeFileAtomic(mods / kNotes, notes.text());
    };

    // O .asi vai por último: se algo falhar antes, o jogo não carrega um menu pela metade.
    for (const PackageFile& file : package) {
        if (file.name == kAsi || file.name == kHook || same(mods / file.name, &file.bytes)) continue;
        if (!writeFileAtomic(mods / file.name, file.bytes)) return InstallResult::WriteFailed;
    }
    const std::string* hook = fileOf(package, kHook);
    const std::string* asi = fileOf(package, kAsi);
    if (!hook || !asi) return InstallResult::WriteFailed;
    if (!present(mods / kHook)) {
        if (!note("hook_added") || !writeFileAtomic(mods / kHook, *hook)) return InstallResult::WriteFailed;
    } else if (!same(mods / kHook, hook) && !hookServes(mods / kHook)) {
        if (!note("hook_replaced") || (!present(mods / kHookBackup) && !CopyFileW((mods / kHook).c_str(), (mods / kHookBackup).c_str(), TRUE)) ||
            !writeFileAtomic(mods / kHook, *hook))
            return InstallResult::WriteFailed;
    }
    // O VIctory Bogdy traz um menu dele; com os dois ligados, um atrapalharia o outro. Ele volta ao desligar o nosso.
    if (present(mods / kBogdy) && (!note("bogdy_off") || !moveOver(mods / kBogdy, mods / kBogdyOff))) return InstallResult::WriteFailed;
    if (!note("installed") || !writeFileAtomic(mods / kAsi, *asi)) return InstallResult::WriteFailed;
    // O antivírus pode tirar o arquivo logo depois de gravado.
    return same(mods / kAsi, asi) && present(mods / kHook) ? InstallResult::Ok : InstallResult::WriteFailed;
}

}  // namespace

InstallResult turnOn(const Port& port, const Package& package) {
    if (!present(port.modsDir.parent_path())) return InstallResult::Missing;
    if (managed(port)) return InstallResult::Managed;
    const bool wasOn = present(port.modsDir / kAsi);
    const InstallResult result = install(port, package);
    // Falhou no meio: o port volta a ser como era.
    if (result != InstallResult::Ok && !wasOn) turnOff(port, package);
    return result;
}

InstallResult turnOff(const Port& port, const Package& package) {
    if (!present(port.modsDir.parent_path())) return InstallResult::Missing;
    if (managed(port)) return InstallResult::Managed;
    const fs::path& mods = port.modsDir;
    const IniFile notes = notesOf(port);
    if (!erase(mods / kAsi)) return InstallResult::WriteFailed;
    if (notes.get("bogdy_off") && present(mods / kBogdyOff) && !present(mods / kBogdy) && !moveOver(mods / kBogdyOff, mods / kBogdy))
        return InstallResult::WriteFailed;
    if (same(mods / kHook, fileOf(package, kHook))) {
        if (notes.get("hook_replaced") && present(mods / kHookBackup)) {
            if (!moveOver(mods / kHookBackup, mods / kHook)) return InstallResult::WriteFailed;
        } else if (notes.get("hook_added") && !otherPlugins(mods) && !erase(mods / kHook)) {
            return InstallResult::WriteFailed;
        }
    }
    erase(mods / kNotes);
    return InstallResult::Ok;
}

std::string portPad(const Port& port) {
    std::string text;
    readFile(port.modsDir / L"VIceMenu" / L"settings.ini", text);
    return Shortcut::parse(IniFile::parse(text).get("menu_pad").value_or("")).value_or(Shortcut{}).text();
}

}  // namespace vicemenu
