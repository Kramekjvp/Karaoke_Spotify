#pragma once
#include <string>

#include <LovyanGFX.hpp>

// O que aparece na tela em um dado momento.
struct Quadro {
    std::string titulo;
    std::string artista;
    std::string anterior;
    std::string atual;  // vazio = pausa instrumental (mostra ♪)
    std::string proxima;
};

// Desenha o quadro inteiro. `g` pode ser o display ou um sprite do mesmo tamanho.
void desenharQuadro(lgfx::LGFXBase& g, const Quadro& q);
