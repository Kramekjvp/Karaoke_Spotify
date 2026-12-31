#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

constexpr uint32_t COR_PADRAO = 0x191414;  // fundo enquanto não há capa
constexpr int LADO_CAPA = 240;

// Capa do álbum, pronta para desenhar.
struct Capa {
    uint32_t cor = COR_PADRAO;     // fundo que combina com a capa (0xRRGGBB)
    std::vector<uint16_t> pixels;  // LADO_CAPA x LADO_CAPA, em RGB565
};

// Cor dominante da imagem, escurecida até o texto branco ficar legível.
uint32_t corDoFundo(const uint8_t* rgb, size_t pixels);

// Razão de contraste da WCAG entre o branco e a cor.
float contrasteComBranco(uint32_t cor);

// Reduz a imagem inteira para `lado` x `lado`, pela média de cada área.
std::vector<uint16_t> reduzirImagem(const uint8_t* rgb, int largura, int altura, int lado);
