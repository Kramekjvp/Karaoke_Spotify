#pragma once
#include <LovyanGFX.hpp>

#include "quadro.hpp"

// Desenha o quadro inteiro. `g` pode ser o display ou um sprite do mesmo tamanho.
void desenharQuadro(lgfx::LGFXBase& g, const Quadro& q);
