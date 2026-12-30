#include "ui/text_metrics.h"

#include <windows.h>
#include <dwrite.h>

namespace vicemenu {

namespace {
constexpr float kMeasureSize = 100.f;
constexpr size_t kMaxCache = 4000;
}

std::wstring widen(const std::string& utf8) {
    const int size = static_cast<int>(utf8.size());
    std::wstring out(MultiByteToWideChar(CP_UTF8, 0, utf8.data(), size, nullptr, 0), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), size, out.data(), static_cast<int>(out.size()));
    return out;
}

std::string narrow(const std::wstring& text) {
    const int size = static_cast<int>(text.size());
    std::string out(WideCharToMultiByte(CP_UTF8, 0, text.data(), size, nullptr, 0, nullptr, nullptr), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), size, out.data(), static_cast<int>(out.size()), nullptr, nullptr);
    return out;
}

TextMetrics::TextMetrics() {
    if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                   reinterpret_cast<IUnknown**>(&factory_))))
        return;
    if (SUCCEEDED(factory_->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STYLE_NORMAL,
                                             DWRITE_FONT_STRETCH_NORMAL, kMeasureSize, L"en-us", &format_)))
        format_->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
}

TextMetrics::~TextMetrics() {
    if (format_) format_->Release();
    if (factory_) factory_->Release();
}

float TextMetrics::width(const std::string& utf8, float size) {
    if (utf8.empty()) return 0;
    const auto known = cache_.find(utf8);
    if (known != cache_.end()) return known->second * size;

    float unit = 0.55f * static_cast<float>(utf8.size());  // sem DirectWrite, uma estimativa
    IDWriteTextLayout* layout = nullptr;
    const std::wstring wide = widen(utf8);
    if (format_ && SUCCEEDED(factory_->CreateTextLayout(wide.c_str(), static_cast<UINT32>(wide.size()), format_, 100000.f,
                                                        1000.f, &layout))) {
        DWRITE_TEXT_METRICS metrics{};
        if (SUCCEEDED(layout->GetMetrics(&metrics))) unit = metrics.widthIncludingTrailingWhitespace / kMeasureSize;
        layout->Release();
    }
    if (cache_.size() >= kMaxCache) cache_.clear();
    cache_.emplace(utf8, unit);
    return unit * size;
}

}  // namespace vicemenu
