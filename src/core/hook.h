// A camada fina sobre o ViceHook: tela, pasta de dados, bloqueio de comandos e log.
#pragma once
#include <filesystem>
#include <string>

#include "ui/canvas.h"
#include "ui/text_metrics.h"

namespace vicemenu {

class HookCanvas : public Canvas {
public:
    explicit HookCanvas(const std::filesystem::path& dataDir);
    void beginFrame();  // relê o tamanho da janela do jogo

    float width() const override { return width_; }
    float height() const override { return height_; }
    void rect(float x, float y, float w, float h, Color color) override;
    void text(const std::string& utf8, float x, float y, float size, Color color, Align align) override;
    bool picture(Picture picture, float x, float y, float w, float h, float opacity) override;
    float textWidth(const std::string& utf8, float size) override { return metrics_.width(utf8, size); }

private:
    TextMetrics metrics_;
    float width_ = 1920, height_ = 1080;
    void* window_ = nullptr;
    int framesToSearch_ = 0;
    int textures_[static_cast<int>(Picture::Count)];
};

// Pasta VIceMenu ao lado do ViceHook.dll. O ViceHook carrega uma cópia do .asi numa pasta temporária: o caminho do
// próprio .asi não serve.
std::filesystem::path dataDirectory();
std::string gameExeName();
void blockGameControls();
void log(const std::string& line);  // "[VIceMenu] ..." no ViceHook.log

}  // namespace vicemenu
