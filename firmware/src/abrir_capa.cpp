#include "abrir_capa.hpp"

#include <LovyanGFX.hpp>

std::shared_ptr<const Capa> abrirCapa(const std::string& jpeg) {
    constexpr int LADO = 300;  // tamanho que o Spotify envia; outros são ajustados
    LGFX_Sprite imagem;
    imagem.setPsram(true);
    imagem.setColorDepth(24);
    if (!imagem.createSprite(LADO, LADO)) return nullptr;
    // Escala 0 = a maior que cabe inteira.
    if (!imagem.drawJpg(reinterpret_cast<const uint8_t*>(jpeg.data()), jpeg.size(), 0, 0, LADO,
                        LADO, 0, 0, 0.0f, 0.0f)) {
        return nullptr;
    }
    std::vector<uint8_t> rgb(LADO * LADO * 3);
    imagem.readRectRGB(0, 0, LADO, LADO, rgb.data());
    auto capa = std::make_shared<Capa>();
    capa->cor = corDoFundo(rgb.data(), LADO * LADO);
    capa->pixels = reduzirImagem(rgb.data(), LADO, LADO, LADO_CAPA);
    return capa;
}
