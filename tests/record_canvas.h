// Tela de mentira: guarda o que foi desenhado.
#pragma once
#include "painter.h"
#include "ui/canvas.h"
#include "ui/text_metrics.h"

class RecordCanvas : public vicemenu::Canvas {
public:
    RecordCanvas(float w, float h, std::string header = {}) : w_(w), h_(h), header_(std::move(header)) {}
    std::vector<DrawCall> calls;

    float width() const override { return w_; }
    float height() const override { return h_; }
    void rect(float x, float y, float w, float h, vicemenu::Color color) override {
        if (w > 0 && h > 0 && (color & 0xFF)) calls.push_back({DrawCall::Rect, x / w_, y / h_, w / w_, h / h_, color, 0, 1, {}});
    }
    void text(const std::string& utf8, float x, float y, float size, vicemenu::Color color, vicemenu::Align align) override {
        if (!utf8.empty() && (color & 0xFF))
            calls.push_back({DrawCall::Text, x / w_, y / h_, 0, size / h_, color, static_cast<int>(align), 1, utf8});
    }
    bool picture(vicemenu::Picture picture, float x, float y, float w, float h, float opacity) override {
        if (header_.empty()) return false;
        calls.push_back({DrawCall::Image, x / w_, y / h_, w / w_, h / h_, 0, 0, opacity,
                         vicemenu::narrow((std::filesystem::path(vicemenu::widen(header_)).parent_path() / (std::string(vicemenu::pictureFile(picture)) + ".png")).wstring())});
        return true;
    }
    float textWidth(const std::string& utf8, float size) override { return metrics_.width(utf8, size); }

private:
    float w_, h_;
    std::string header_;
    vicemenu::TextMetrics metrics_;
};
