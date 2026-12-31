// Desenha as telas da demonstração em PNG, com o mesmo código do firmware.
#include <cstdio>

#include "../src/tela.hpp"

#include "demo.hpp"

int main() {
    LGFX_Sprite tela;
    tela.setColorDepth(16);
    if (!tela.createSprite(480, 320)) return 1;
    for (size_t i = 0; i < DEMO_TOTAL; ++i) {
        desenharQuadro(tela, DEMO[i]);
        size_t tamanho = 0;
        void* png = tela.createPng(&tamanho, 0, 0, tela.width(), tela.height());
        const std::string nome = "tela" + std::to_string(i + 1) + ".png";
        FILE* f = fopen(nome.c_str(), "wb");
        if (!png || !f) return 1;
        fwrite(png, 1, tamanho, f);
        fclose(f);
        printf("%s\n", nome.c_str());
    }
}
