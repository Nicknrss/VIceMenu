#include "painter.h"

#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wincodec.h>
#include <wrl/client.h>

#include "ui/canvas.h"
#include "ui/text_metrics.h"

using Microsoft::WRL::ComPtr;

namespace {

D2D1_COLOR_F toD2D(uint32_t c) {
    return D2D1::ColorF((c >> 24 & 255) / 255.f, (c >> 16 & 255) / 255.f, (c >> 8 & 255) / 255.f, (c & 255) / 255.f);
}

struct Painter {
    ComPtr<IWICImagingFactory> wic;
    ComPtr<ID2D1Factory> d2d;
    ComPtr<IDWriteFactory> write;
    ComPtr<ID2D1RenderTarget> target;
    ComPtr<ID2D1SolidColorBrush> brush;
    float w, h;

    void rect(float x, float y, float rw, float rh, uint32_t color) {
        brush->SetColor(toD2D(color));
        target->FillRectangle(D2D1::RectF(x * w, y * h, (x + rw) * w, (y + rh) * h), brush.Get());
    }

    void scene(int kind) {
        const uint32_t sky[2][2] = {{0x3A2A5CFF, 0xF08A6AFF}, {0x6FB4E8FF, 0xDDEFF7FF}};
        const uint32_t ground[2][2] = {{0x4A3148FF, 0x1C1622FF}, {0xC9BFA8FF, 0x8F8A80FF}};
        const uint32_t city[2] = {0x2B1D3AFF, 0x9DB2C2FF};
        const int s = kind - 1;
        for (int i = 0; i < 90; i++) rect(0, 0.6f * i / 90, 1, 0.6f / 90 + 0.001f, vicemenu::blend(sky[s][0], sky[s][1], i / 89.f));
        for (int i = 0; i < 26; i++) {
            const float height = 0.06f + 0.05f * ((i * 7) % 5);
            rect(i / 26.f, 0.6f - height, 1 / 30.f, height, city[s]);
        }
        for (int i = 0; i < 60; i++) rect(0, 0.6f + 0.4f * i / 60, 1, 0.4f / 60 + 0.001f, vicemenu::blend(ground[s][0], ground[s][1], i / 59.f));
        // Onde ficam o radar e a mira, para ver se o menu os cobre.
        brush->SetColor(D2D1::ColorF(1, 1, 1, 0.8f));
        target->FillEllipse(D2D1::Ellipse(D2D1::Point2F(w / 2, h / 2), h * 0.003f, h * 0.003f), brush.Get());
        brush->SetColor(D2D1::ColorF(0, 0, 0, 0.45f));
        target->FillEllipse(D2D1::Ellipse(D2D1::Point2F(w * 0.028f + h * 0.1f, h * 0.87f), h * 0.1f, h * 0.1f), brush.Get());
    }

    void image(const DrawCall& c) {
        ComPtr<IWICBitmapDecoder> decoder;
        ComPtr<IWICBitmapFrameDecode> frame;
        ComPtr<IWICFormatConverter> converter;
        ComPtr<ID2D1Bitmap> bitmap;
        if (FAILED(wic->CreateDecoderFromFilename(vicemenu::widen(c.text).c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder)) ||
            FAILED(decoder->GetFrame(0, &frame)) || FAILED(wic->CreateFormatConverter(&converter)) ||
            FAILED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeMedianCut)) ||
            FAILED(target->CreateBitmapFromWicBitmap(converter.Get(), nullptr, &bitmap)))
            return;
        target->DrawBitmap(bitmap.Get(), D2D1::RectF(c.x * w, c.y * h, (c.x + c.w) * w, (c.y + c.h) * h), c.opacity, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
    }

    void text(const DrawCall& c) {
        ComPtr<IDWriteTextFormat> format;
        const float size = c.h * h, x = c.x * w, y = c.y * h;
        if (FAILED(write->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, size, L"en-us", &format)))
            return;
        format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        format->SetTextAlignment(c.align == 1 ? DWRITE_TEXT_ALIGNMENT_CENTER : c.align == 2 ? DWRITE_TEXT_ALIGNMENT_TRAILING : DWRITE_TEXT_ALIGNMENT_LEADING);
        const std::wstring wide = vicemenu::widen(c.text);
        brush->SetColor(toD2D(c.color));
        target->DrawText(wide.c_str(), static_cast<UINT32>(wide.size()), format.Get(),
                         D2D1::RectF(c.align ? x - w : x, y, c.align == 2 ? x : x + w, y + size * 2), brush.Get());
    }
};

}  // namespace

bool paintPng(const std::vector<DrawCall>& calls, int width, int height, int scene, const std::filesystem::path& out) {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    Painter p;
    p.w = static_cast<float>(width);
    p.h = static_cast<float>(height);
    ComPtr<IWICBitmap> bitmap;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&p.wic))) ||
        FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, p.d2d.GetAddressOf())) ||
        FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(p.write.GetAddressOf()))) ||
        FAILED(p.wic->CreateBitmap(width, height, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad, &bitmap)) ||
        FAILED(p.d2d->CreateWicBitmapRenderTarget(bitmap.Get(), D2D1::RenderTargetProperties(), &p.target)) ||
        FAILED(p.target->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0, 1), &p.brush)))
        return false;
    p.target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    p.target->BeginDraw();
    p.target->Clear(D2D1::ColorF(0, 0, 0, scene ? 1.f : 0.f));
    if (scene) p.scene(scene);
    for (const DrawCall& c : calls) {
        if (c.kind == DrawCall::Rect) p.rect(c.x, c.y, c.w, c.h, c.color);
        else if (c.kind == DrawCall::Text) p.text(c);
        else p.image(c);
    }
    if (FAILED(p.target->EndDraw())) return false;

    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
    return SUCCEEDED(p.wic->CreateStream(&stream)) && SUCCEEDED(stream->InitializeFromFilename(out.c_str(), GENERIC_WRITE)) &&
           SUCCEEDED(p.wic->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) &&
           SUCCEEDED(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache)) && SUCCEEDED(encoder->CreateNewFrame(&frame, nullptr)) &&
           SUCCEEDED(frame->Initialize(nullptr)) && SUCCEEDED(frame->SetSize(width, height)) && SUCCEEDED(frame->SetPixelFormat(&format)) &&
           SUCCEEDED(frame->WriteSource(bitmap.Get(), nullptr)) && SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
}
