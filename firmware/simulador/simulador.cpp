// Desenha as telas da demonstração em PNG, com o mesmo código do firmware.
//   simulador [capa.jpg]
#include <cstdio>
#include <fstream>
#include <iterator>

#include "../src/abrir_capa.hpp"
#include "../src/tela.hpp"
#include "demo.hpp"

static bool salvar(LGFX_Sprite& tela, const std::string& nome) {
    size_t tamanho = 0;
    void* png = tela.createPng(&tamanho, 0, 0, tela.width(), tela.height());
    FILE* f = fopen(nome.c_str(), "wb");
    if (!png || !f) return false;
    fwrite(png, 1, tamanho, f);
    fclose(f);
    printf("%s\n", nome.c_str());
    return true;
}

int main(int argc, char** argv) {
    std::shared_ptr<const Capa> capa;
    if (argc > 1) {
        std::ifstream arquivo(argv[1], std::ios::binary);
        capa = abrirCapa({std::istreambuf_iterator<char>(arquivo), {}});
        if (!capa) {
            fprintf(stderr, "Nao consegui abrir %s\n", argv[1]);
            return 1;
        }
        printf("cor do fundo: #%06x\n", static_cast<unsigned>(capa->cor));
    }
    LGFX_Sprite tela;
    tela.setColorDepth(16);
    if (!tela.createSprite(480, 320)) return 1;
    int n = 0;
    for (const Quadro& q : montarDemo(capa)) {
        desenharQuadro(tela, q);
        if (!salvar(tela, "tela" + std::to_string(++n) + ".png")) return 1;
    }
}
