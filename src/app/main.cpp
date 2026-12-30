// VIceMenu.exe: liga o menu nos ports para quem não usa o VIceStation. Um arquivo só, sem instalação; leva o pacote
// inteiro embutido. Não abre o jogo e não fica rodando depois de fechado.
#include <windows.h>
#include <windowsx.h>
#include <d2d1.h>
#include <dwmapi.h>
#include <dwrite.h>
#include <shlobj.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <algorithm>

#include "app/resources.h"
#include "app/window_view.h"
#include "config/ini.h"
#include "core/files.h"
#include "i18n/texts.h"
#include "ui/text_metrics.h"

using Microsoft::WRL::ComPtr;
namespace fs = std::filesystem;

namespace vicemenu {
namespace {

std::string resourceBytes(int id) {
    HRSRC found = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!found) return {};
    return std::string(static_cast<const char*>(LockResource(LoadResource(nullptr, found))), SizeofResource(nullptr, found));
}

Package loadPackage() {
    Package package;
    std::string index = resourceBytes(PACKAGE_INDEX);
    int id = PACKAGE_INDEX;
    for (size_t at = 0; at < index.size();) {
        const size_t end = std::min(index.find('\n', at), index.size());
        std::wstring name = widen(std::string(trim(std::string_view(index).substr(at, end - at))));
        std::replace(name.begin(), name.end(), L'/', L'\\');
        if (!name.empty()) package.push_back({name, resourceBytes(++id)});
        at = end + 1;
    }
    return package;
}

class WindowCanvas : public Canvas {
public:
    bool begin(HWND window, const std::string& headerPng) {
        if (!d2d_ && (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, d2d_.GetAddressOf())) ||
                      FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(write_.GetAddressOf())))))
            return false;
        RECT client{};
        GetClientRect(window, &client);
        const D2D1_SIZE_U size = D2D1::SizeU(client.right, client.bottom);
        if (!target_) {
            // 96 DPI fixos: aqui tudo já vem em pixels.
            const auto props = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT, D2D1::PixelFormat(), 96, 96);
            if (FAILED(d2d_->CreateHwndRenderTarget(props, D2D1::HwndRenderTargetProperties(window, size), &target_)) ||
                FAILED(target_->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0), &brush_)))
                return false;
            loadHeader(headerPng);
        }
        target_->Resize(size);
        width_ = static_cast<float>(client.right);
        height_ = static_cast<float>(client.bottom);
        target_->BeginDraw();
        return true;
    }
    // false quando o desenho não chegou à tela (monitor desligado, placa de vídeo reiniciada): é preciso repetir.
    bool end() {
        const HRESULT result = target_->EndDraw();
        if (SUCCEEDED(result)) return !(target_->CheckWindowState() & D2D1_WINDOW_STATE_OCCLUDED);
        header_.Reset();
        brush_.Reset();
        target_.Reset();
        return false;
    }

    float width() const override { return width_; }
    float height() const override { return height_; }
    void rect(float x, float y, float w, float h, Color color) override {
        setColor(color);
        target_->FillRectangle(D2D1::RectF(x, y, x + w, y + h), brush_.Get());
    }
    void text(const std::string& utf8, float x, float y, float size, Color color, Align align) override {
        ComPtr<IDWriteTextFormat> format;
        if (FAILED(write_->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, size, L"en-us", &format)))
            return;
        format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        // Alinha pela largura medida: a caixa começa sempre no texto.
        const float shift = align == Align::Left ? 0 : textWidth(utf8, size) * (align == Align::Center ? 0.5f : 1.f);
        const std::wstring wide = widen(utf8);
        setColor(color);
        target_->DrawText(wide.c_str(), static_cast<UINT32>(wide.size()), format.Get(), D2D1::RectF(x - shift, y, x - shift + 4000, y + size * 2), brush_.Get());
    }
    bool picture(Picture, float x, float y, float w, float h, float opacity) override {
        if (!header_) return false;
        target_->DrawBitmap(header_.Get(), D2D1::RectF(x, y, x + w, y + h), opacity, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
        return true;
    }
    float textWidth(const std::string& utf8, float size) override { return metrics_.width(utf8, size); }

private:
    void setColor(Color c) {
        brush_->SetColor(D2D1::ColorF((c >> 24 & 255) / 255.f, (c >> 16 & 255) / 255.f, (c >> 8 & 255) / 255.f, (c & 255) / 255.f));
    }
    void loadHeader(const std::string& png) {
        ComPtr<IWICImagingFactory> wic;
        ComPtr<IWICStream> stream;
        ComPtr<IWICBitmapDecoder> decoder;
        ComPtr<IWICBitmapFrameDecode> frame;
        ComPtr<IWICFormatConverter> converter;
        if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic))) && SUCCEEDED(wic->CreateStream(&stream)) &&
            SUCCEEDED(stream->InitializeFromMemory(reinterpret_cast<BYTE*>(const_cast<char*>(png.data())), static_cast<DWORD>(png.size()))) &&
            SUCCEEDED(wic->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &decoder)) && SUCCEEDED(decoder->GetFrame(0, &frame)) &&
            SUCCEEDED(wic->CreateFormatConverter(&converter)) &&
            SUCCEEDED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeMedianCut)))
            target_->CreateBitmapFromWicBitmap(converter.Get(), nullptr, &header_);
    }

    ComPtr<ID2D1Factory> d2d_;
    ComPtr<IDWriteFactory> write_;
    ComPtr<ID2D1HwndRenderTarget> target_;
    ComPtr<ID2D1SolidColorBrush> brush_;
    ComPtr<ID2D1Bitmap> header_;
    TextMetrics metrics_;
    float width_ = 0, height_ = 0;
};

class Window {
    static constexpr UINT_PTR kRepaintTimer = 1;

public:
    int run(HINSTANCE instance, int show) {
        package_ = loadPackage();
        for (const PackageFile& file : package_)
            if (file.name == L"VIceMenu\\images\\header.png") header_ = file.bytes;
        useSystemLanguage();
        load();

        WNDCLASSEXW type{sizeof(type)};
        type.lpfnWndProc = procedure;
        type.hInstance = instance;
        type.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        type.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(IDI_APP));
        type.hbrBackground = CreateSolidBrush(RGB(0x12, 0x0A, 0x1C));
        type.lpszClassName = L"VIceMenuApp";
        RegisterClassExW(&type);
        constexpr DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
        window_ = CreateWindowExW(0, type.lpszClassName, L"VIceMenu", style, CW_USEDEFAULT, CW_USEDEFAULT, 100, 100, nullptr, nullptr, instance, this);
        if (!window_) return 1;
        const BOOL dark = TRUE;
        const COLORREF caption = RGB(0x1A, 0x0D, 0x26), captionText = RGB(0xF6, 0xED, 0xF3);
        DwmSetWindowAttribute(window_, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof(dark));
        DwmSetWindowAttribute(window_, 35 /* DWMWA_CAPTION_COLOR */, &caption, sizeof(caption));
        DwmSetWindowAttribute(window_, 36 /* DWMWA_TEXT_COLOR */, &captionText, sizeof(captionText));
        resize(GetDpiForWindow(window_), nullptr);
        ShowWindow(window_, show);
        MSG message;
        while (GetMessageW(&message, nullptr, 0, 0) > 0) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        return 0;
    }

private:
    static LRESULT CALLBACK procedure(HWND window, UINT message, WPARAM w, LPARAM l) {
        if (message == WM_NCCREATE) SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams));
        auto self = reinterpret_cast<Window*>(GetWindowLongPtrW(window, GWLP_USERDATA));
        return self && self->window_ ? self->handle(message, w, l) : DefWindowProcW(window, message, w, l);
    }

    LRESULT handle(UINT message, WPARAM w, LPARAM l) {
        switch (message) {
            case WM_PAINT: {
                ValidateRect(window_, nullptr);
                bool shown = false;
                if (canvas_.begin(window_, header_)) {
                    drawWindow(canvas_, state_, hover_, scale_);
                    shown = canvas_.end();
                }
                if (!shown) SetTimer(window_, kRepaintTimer, 500, nullptr);
                return 0;
            }
            case WM_TIMER:
                KillTimer(window_, kRepaintTimer);
                repaint();
                return 0;
            case WM_DPICHANGED: resize(HIWORD(w), reinterpret_cast<RECT*>(l)); return 0;
            case WM_ACTIVATE:
                // O jogador pode ter mexido na pasta, ou no VIceStation, nesse meio-tempo.
                if (LOWORD(w) != WA_INACTIVE) refresh();
                break;
            case WM_MOUSEMOVE: {
                const Hit hit = hitTest(state_, static_cast<float>(GET_X_LPARAM(l)), static_cast<float>(GET_Y_LPARAM(l)), scale_);
                TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, window_, 0};
                TrackMouseEvent(&track);
                if (!(hit == hover_)) {
                    hover_ = hit;
                    repaint();
                }
                return 0;
            }
            case WM_MOUSELEAVE: hover_ = {}; repaint(); return 0;
            case WM_SETCURSOR:
                if (LOWORD(l) == HTCLIENT && hover_.kind != Hit::None) {
                    SetCursor(LoadCursorW(nullptr, IDC_HAND));
                    return TRUE;
                }
                break;
            case WM_LBUTTONUP:
                state_.showFocus = false;
                activate(hitTest(state_, static_cast<float>(GET_X_LPARAM(l)), static_cast<float>(GET_Y_LPARAM(l)), scale_));
                return 0;
            case WM_MOUSEWHEEL: scrollTo(state_.scroll - (GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1 : -1)); return 0;
            case WM_KEYDOWN: onKey(static_cast<int>(w)); return 0;
            case WM_DESTROY: PostQuitMessage(0); return 0;
        }
        return DefWindowProcW(window_, message, w, l);
    }

    void onKey(int vk) {
        const int count = static_cast<int>(state_.ports.size());
        const bool row = state_.focus < count;
        if (vk == VK_ESCAPE) {
            DestroyWindow(window_);
            return;
        }
        if (vk == VK_RETURN || vk == VK_SPACE) return activate(row ? Hit{Hit::Switch, state_.focus} : Hit{Hit::Add, -1});
        if (vk == VK_DELETE && row) return activate({Hit::Forget, state_.focus});
        const bool back = vk == VK_UP || (vk == VK_TAB && GetKeyState(VK_SHIFT) < 0);
        if (!back && vk != VK_DOWN && vk != VK_TAB) return;
        if (state_.showFocus) state_.focus = (state_.focus + (back ? count : 1)) % (count + 1);
        state_.showFocus = true;
        if (state_.focus < count) scrollTo(std::clamp(state_.scroll, state_.focus - kVisiblePorts + 1, state_.focus));
        repaint();
    }

    void activate(Hit hit) {
        if (hit.kind == Hit::Add) return add();
        if (hit.kind == Hit::None) return;
        PortRow& row = state_.ports[hit.index];
        if (hit.kind == Hit::Forget) {
            const bool on = row.state == PortState::On || row.state == PortState::Outdated;
            say(NoticeKind::Info, on ? fillIn(tr("exe.forgotten.on", "{0} left the list. The menu is still on there."), row.port.name) : std::string());
            state_.ports.erase(state_.ports.begin() + hit.index);
            hover_ = {};
            save();
            return refresh();
        }
        if (row.state == PortState::Managed) return say(NoticeKind::Info, tr("exe.managed.help", "This port gets the menu from VIceStation. Turn it on or off there."));
        const bool off = row.state == PortState::On;  // num port desatualizado, o clique atualiza
        const InstallResult result = off ? turnOff(row.port, package_) : turnOn(row.port, package_);
        if (result == InstallResult::WriteFailed)
            say(NoticeKind::Error, tr("exe.failed", "Couldn't write to the port's folder. Close the game, check the antivirus and try again."));
        else if (result == InstallResult::Ok)
            say(NoticeKind::Done, off ? tr("exe.done.off", "Menu off. Your settings are kept.") : tr("exe.done.on", "Done. Now open the game as usual."));
        refresh();
    }

    void add() {
        ComPtr<IFileOpenDialog> dialog;
        ComPtr<IShellItem> item;
        FILEOPENDIALOGOPTIONS options = 0;
        PWSTR path = nullptr;
        if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))) return;
        dialog->GetOptions(&options);
        dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
        dialog->SetTitle(widen(tr("exe.pick", "Choose the port's folder")).c_str());
        if (FAILED(dialog->Show(window_)) || FAILED(dialog->GetResult(&item)) || FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) return;
        const auto port = findPort(path);
        CoTaskMemFree(path);
        if (!port) return say(NoticeKind::Error, tr("exe.unknown", "There's no known port in that folder. Choose the one with the port's .exe or its \"bin\" folder."));
        const int count = static_cast<int>(state_.ports.size());
        int at = 0;
        while (at < count && _wcsicmp(state_.ports[at].port.root.c_str(), port->root.c_str())) at++;
        if (at == count) state_.ports.push_back({*port, PortState::Off, {}});
        state_.focus = at;
        say(NoticeKind::Info, {});
        scrollTo(at);
        save();
        refresh();
    }

    void say(NoticeKind kind, std::string text) {
        state_.messageKind = kind;
        state_.message = std::move(text);
        repaint();
    }

    void refresh() {
        for (PortRow& row : state_.ports) {
            row.state = portState(row.port, package_);
            row.pad = portPad(row.port);
        }
        state_.focus = std::min(state_.focus, static_cast<int>(state_.ports.size()));
        scrollTo(state_.scroll);
    }

    void scrollTo(int scroll) {
        state_.scroll = std::clamp(scroll, 0, std::max(static_cast<int>(state_.ports.size()) - kVisiblePorts, 0));
        repaint();
    }

    void repaint() { InvalidateRect(window_, nullptr, FALSE); }

    void resize(UINT dpi, const RECT* suggested) {
        scale_ = dpi / 96.f;
        RECT size{0, 0, static_cast<LONG>(kWindowWidth * scale_), static_cast<LONG>(kWindowHeight * scale_)};
        AdjustWindowRectExForDpi(&size, static_cast<DWORD>(GetWindowLongPtrW(window_, GWL_STYLE)), FALSE, 0, dpi);
        SetWindowPos(window_, nullptr, suggested ? suggested->left : 0, suggested ? suggested->top : 0, size.right - size.left, size.bottom - size.top,
                     SWP_NOZORDER | SWP_NOACTIVATE | (suggested ? 0 : SWP_NOMOVE));
        repaint();
    }

    void useSystemLanguage() {
        wchar_t name[LOCALE_NAME_MAX_LENGTH] = L"";
        GetUserDefaultLocaleName(name, LOCALE_NAME_MAX_LENGTH);
        // Basta a língua: quem usa pt-PT recebe o português que existe.
        const std::string wanted = narrow(name).substr(0, 2);
        for (const Language& language : languages()) {
            if (wanted != std::string(language.code).substr(0, 2)) continue;
            const std::wstring file = L"VIceMenu\\lang\\" + widen(language.code) + L".ini";
            for (const PackageFile& entry : package_)
                if (entry.name == file) useLanguageText(entry.bytes);
        }
    }

    // As pastas da lista, uma por linha, em %LOCALAPPDATA%\VIceMenu\ports.txt.
    static fs::path listFile() {
        PWSTR base = nullptr;
        fs::path path;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &base))) path = fs::path(base) / L"VIceMenu" / L"ports.txt";
        CoTaskMemFree(base);
        return path;
    }

    void load() {
        std::string text;
        readFile(listFile(), text);
        for (size_t at = 0; at < text.size();) {
            const size_t end = std::min(text.find('\n', at), text.size());
            const std::string line(trim(std::string_view(text).substr(at, end - at)));
            at = end + 1;
            if (line.empty()) continue;
            const fs::path root = widen(line);
            // Uma pasta que sumiu (um disco desligado, por exemplo) continua na lista.
            const auto port = findPort(root);
            state_.ports.push_back({port ? *port : Port{narrow(root.filename().wstring()), root, root / L"?" / L"mods", {}}, PortState::Off, {}});
        }
        refresh();
    }

    void save() {
        std::string text;
        for (const PortRow& row : state_.ports) text += narrow(row.port.root.wstring()) + "\n";
        writeFileAtomic(listFile(), text);
    }

    HWND window_ = nullptr;
    WindowCanvas canvas_;
    WindowState state_;
    Hit hover_;
    Package package_;
    std::string header_;
    float scale_ = 1;
};

}  // namespace
}  // namespace vicemenu

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE))) return 1;
    int code;
    {
        vicemenu::Window window;
        code = window.run(instance, show);
    }
    CoUninitialize();
    return code;
}
