#pragma once
#include <LovyanGFX.hpp>

#include "quadro.hpp"

// A tela de letras tem duas partes: os versos em cima e o rodapé embaixo.
constexpr int ALTURA_VERSOS = 252;

// Desenha o quadro inteiro. `g` pode ser o display ou um sprite do mesmo tamanho.
void desenharQuadro(lgfx::LGFXBase& g, const Quadro& q);

// Só a área dos versos, começando em `y0`.
void desenharVersos(lgfx::LGFXBase& g, const Quadro& q, int y0);

// Só o rodapé: música, artista, pausa e tempo.
void desenharRodape(lgfx::LGFXBase& g, const Quadro& q);
