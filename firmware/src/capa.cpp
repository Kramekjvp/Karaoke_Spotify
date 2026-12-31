#include "capa.hpp"

#include <algorithm>
#include <cmath>

namespace {

constexpr float CONTRASTE_MINIMO = 6.0f;
constexpr int MATIZES = 24;

struct Soma {
    float peso = 0, r = 0, g = 0, b = 0;
    void juntar(const Soma& o) {
        peso += o.peso;
        r += o.r;
        g += o.g;
        b += o.b;
    }
};

float linear(int canal) {
    const float c = canal / 255.0f;
    return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
}

uint32_t montar(float r, float g, float b) {
    const auto canal = [](float c) {
        return static_cast<uint32_t>(std::max(0.0f, std::min(255.0f, c + 0.5f)));
    };
    return canal(r) << 16 | canal(g) << 8 | canal(b);
}

}  // namespace

float contrasteComBranco(uint32_t cor) {
    const float luz = 0.2126f * linear(cor >> 16 & 255) + 0.7152f * linear(cor >> 8 & 255) +
                      0.0722f * linear(cor & 255);
    return 1.05f / (luz + 0.05f);
}

uint32_t corDoFundo(const uint8_t* rgb, size_t pixels) {
    if (pixels == 0) return COR_PADRAO;
    // Soma as cores por matiz, com peso pela saturação: um fundo branco ou preto
    // não esconde a cor que caracteriza a capa.
    Soma porMatiz[MATIZES];
    float total = 0, cinza = 0;
    for (size_t i = 0; i < pixels; ++i) {
        const float r = rgb[3 * i], g = rgb[3 * i + 1], b = rgb[3 * i + 2];
        const float maior = std::max(r, std::max(g, b));
        const float croma = maior - std::min(r, std::min(g, b));
        cinza += (r + g + b) / 3;
        if (croma < 20) continue;
        float h = maior == r ? (g - b) / croma : maior == g ? 2 + (b - r) / croma : 4 + (r - g) / croma;
        if (h < 0) h += 6;
        const float peso = croma / 255;
        porMatiz[static_cast<int>(h * MATIZES / 6) % MATIZES].juntar({peso, r * peso, g * peso, b * peso});
        total += peso;
    }

    float r, g, b;
    if (total / pixels < 0.04f) {  // praticamente em preto e branco
        r = g = b = cinza / pixels;
    } else {
        // Junta cada matiz ao seguinte, para uma cor na divisa entre dois matizes não perder.
        Soma melhor;
        for (int m = 0; m < MATIZES; ++m) {
            Soma s = porMatiz[m];
            s.juntar(porMatiz[(m + 1) % MATIZES]);
            if (s.peso > melhor.peso) melhor = s;
        }
        r = melhor.r / melhor.peso;
        g = melhor.g / melhor.peso;
        b = melhor.b / melhor.peso;
    }
    // Nem tão escura que pareça preta, nem tão clara que apague o texto.
    const float maior = std::max(r, std::max(g, b));
    if (maior < 48) {
        const float fator = maior > 0 ? 48 / maior : 0;
        r = maior > 0 ? r * fator : 48;
        g = maior > 0 ? g * fator : 48;
        b = maior > 0 ? b * fator : 48;
    }
    while (contrasteComBranco(montar(r, g, b)) < CONTRASTE_MINIMO) {
        r *= 0.96f;
        g *= 0.96f;
        b *= 0.96f;
    }
    return montar(r, g, b);
}

std::vector<uint16_t> reduzirImagem(const uint8_t* rgb, int largura, int altura, int lado) {
    // Coordenadas multiplicadas por `lado`, para pesar os pixels cortados na divisa.
    const auto cobre = [lado](int pixel, int inicio, int fim) {
        return std::min((pixel + 1) * lado, fim) - std::max(pixel * lado, inicio);
    };
    std::vector<uint16_t> saida(static_cast<size_t>(lado) * lado);
    for (int y = 0; y < lado; ++y) {
        const int y0 = y * altura, y1 = y0 + altura;
        for (int x = 0; x < lado; ++x) {
            const int x0 = x * largura, x1 = x0 + largura;
            float soma[3] = {};
            for (int v = y0 / lado; v * lado < y1; ++v) {
                const int pesoY = cobre(v, y0, y1);
                for (int u = x0 / lado; u * lado < x1; ++u) {
                    const float peso = static_cast<float>(pesoY * cobre(u, x0, x1));
                    for (int k = 0; k < 3; ++k) soma[k] += peso * rgb[3 * (v * largura + u) + k];
                }
            }
            const float area = static_cast<float>(largura) * altura;
            const auto canal = [&](int k, int maximo) {
                return static_cast<uint16_t>(soma[k] / area * maximo / 255 + 0.5f);
            };
            saida[y * lado + x] = canal(0, 31) << 11 | canal(1, 63) << 5 | canal(2, 31);
        }
    }
    return saida;
}
