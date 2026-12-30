#include "core/hook.h"

#include "main.h"

namespace vicemenu {

namespace {

// A maior janela visível do processo é a do jogo.
HWND findGameWindow() {
    struct Search { HWND window = nullptr; long long area = 0; } best;
    EnumWindows([](HWND window, LPARAM param) -> BOOL {
        DWORD process = 0;
        GetWindowThreadProcessId(window, &process);
        if (process != GetCurrentProcessId() || !IsWindowVisible(window)) return TRUE;
        wchar_t type[32] = L"";
        GetClassNameW(window, type, 32);
        if (!wcscmp(type, L"ViceHookOverlay") || !wcscmp(type, L"ConsoleWindowClass")) return TRUE;
        RECT client{};
        GetClientRect(window, &client);
        auto& found = *reinterpret_cast<Search*>(param);
        const long long area = static_cast<long long>(client.right) * client.bottom;
        if (area > found.area) found = {window, area};
        return TRUE;
    }, reinterpret_cast<LPARAM>(&best));
    return best.window;
}

std::filesystem::path modulePath(HMODULE module) {
    std::wstring path(1024, L'\0');
    path.resize(GetModuleFileNameW(module, path.data(), static_cast<DWORD>(path.size())));
    return path;
}

}  // namespace

HookCanvas::HookCanvas(const std::filesystem::path& dataDir) {
    for (int i = 0; i < static_cast<int>(Picture::Count); i++)
        textures_[i] = createTexture(narrow((dataDir / L"images" / (std::string(pictureFile(static_cast<Picture>(i))) + ".png")).wstring()).c_str());
}

void HookCanvas::beginFrame() {
    HWND window = static_cast<HWND>(window_);
    if (!window || !IsWindow(window)) {
        // Procurar em todo quadro custaria caro enquanto a janela não existe.
        if (framesToSearch_-- > 0) return;
        framesToSearch_ = 60;
        window_ = window = findGameWindow();
        if (!window) return;
    }
    RECT client{};
    if (!GetClientRect(window, &client) || client.right < 320 || client.bottom < 200) return;
    width_ = static_cast<float>(client.right);
    height_ = static_cast<float>(client.bottom);
}

void HookCanvas::rect(float x, float y, float w, float h, Color color) {
    if (w > 0 && h > 0) drawRect(x / width_, y / height_, w / width_, h / height_, color);
}

void HookCanvas::text(const std::string& utf8, float x, float y, float size, Color color, Align align) {
    if (!utf8.empty()) drawText(utf8.c_str(), x / width_, y / height_, size / height_, color, static_cast<int>(align));
}

bool HookCanvas::picture(Picture picture, float x, float y, float w, float h, float opacity) {
    const int texture = textures_[static_cast<int>(picture)];
    if (texture < 0) return false;
    drawImage(texture, x / width_, y / height_, w / width_, h / height_, opacity);
    return true;
}

std::filesystem::path dataDirectory() { return modulePath(GetModuleHandleW(L"ViceHook.dll")).parent_path() / L"VIceMenu"; }

std::string gameExeName() { return narrow(modulePath(nullptr).filename().wstring()); }

void blockGameControls() { blockGameInput(VH_BLOCK_KEYBOARD | VH_BLOCK_PAD_NAV); }

void log(const std::string& line) { logLine(("[VIceMenu] " + line).c_str()); }

}  // namespace vicemenu
