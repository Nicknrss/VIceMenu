// Pinta uma lista de desenho num PNG com Direct2D e DirectWrite e a mesma fonte do ViceHook: a prévia fica como no
// jogo, fora a cena atrás.
#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

struct DrawCall {
    enum Kind { Rect, Text, Image } kind;
    float x, y, w, h;  // 0 a 1; no texto, h é o tamanho da fonte
    uint32_t color;
    int align;
    float opacity;
    std::string text;  // no desenho de imagem, o caminho
};

// Com `scene`, põe atrás uma paisagem inventada, para julgar a leitura: 1 entardecer, 2 dia claro.
bool paintPng(const std::vector<DrawCall>& calls, int width, int height, int scene, const std::filesystem::path& out);
