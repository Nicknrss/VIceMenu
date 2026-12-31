// Onde o menu desenha. Em pixels, origem no alto à esquerda. No jogo é o ViceHook (core/hook.cpp); nos testes e
// na imagem de prévia, outra implementação.
#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace vicemenu {

using Color = uint32_t;  // 0xRRGGBBAA

Color fade(Color color, float amount);           // multiplica a opacidade
Color blend(Color from, Color to, float amount);  // 0 = from, 1 = to
double contrast(Color a, Color b);                // razão de contraste WCAG, sem olhar a opacidade

enum class Align { Left = 0, Center = 1, Right = 2 };
enum class Picture { Header, Player, Wanted, Money, Profile, Vehicle, Weapon, Teleport, World, Music, Settings, About, Count };
// Nome do arquivo em VIceMenu\\images.
const char* pictureFile(Picture picture);

class Canvas {
public:
    virtual ~Canvas() = default;
    virtual float width() const = 0;
    virtual float height() const = 0;
    virtual void rect(float x, float y, float w, float h, Color color) = 0;
    // `y` é o topo da linha; `size` é o tamanho da fonte.
    virtual void text(const std::string& utf8, float x, float y, float size, Color color, Align align) = 0;
    // false quando a imagem não existe: quem chama desenha um substituto.
    virtual bool picture(Picture picture, float x, float y, float w, float h, float opacity) = 0;
    virtual float textWidth(const std::string& utf8, float size) = 0;

    // Texto centrado na vertical em `middle`.
    void textMid(const std::string& utf8, float x, float middle, float size, Color color, Align align = Align::Left);
    void gradientDown(float x, float y, float w, float h, Color top, Color bottom);
    // Cantos redondos. O ViceHook só tem retângulos retos: a curva é montada linha a linha, com a borda suavizada.
    // As medidas devem vir em pixels inteiros.
    void round(float x, float y, float w, float h, float radius, Color top, Color bottom);
    void round(float x, float y, float w, float h, float radius, Color color) { round(x, y, w, h, radius, color, color); }
    // Com contorno por fora do preenchimento.
    void card(float x, float y, float w, float h, float radius, float line, Color border, Color top, Color bottom);
};

// Corta com reticências o que não couber.
std::string fit(Canvas& canvas, const std::string& text, float size, float maxWidth);
// Quebra em linhas; a última leva reticências se sobrar texto. Funciona sem espaços (chinês).
std::vector<std::string> wrap(Canvas& canvas, const std::string& text, float size, float maxWidth, int maxLines);

}  // namespace vicemenu
