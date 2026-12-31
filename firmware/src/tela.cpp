#include "tela.hpp"

#include <algorithm>
#include <vector>

#include "fontes.hpp"
#include "logo.hpp"
#include "texto.hpp"

namespace {

constexpr int MARGEM = 20;
constexpr size_t MAX_LINHAS_GRANDE = 3;
constexpr size_t MAX_LINHAS_MEDIA = 4;
constexpr int LADO_QR = 256;  // com a borda branca
constexpr int BORDA_QR = 14;

constexpr uint32_t BRANCO = 0xFFFFFFu;
constexpr uint32_t ALERTA = 0xFFB74Du;

// Branco com transparência sobre o fundo (0 a 100).
uint32_t brancoSobre(uint32_t fundo, int porcento) {
    uint32_t cor = 0;
    for (int desloc : {16, 8, 0}) {
        const int c = fundo >> desloc & 255;
        cor |= static_cast<uint32_t>(c + (255 - c) * porcento / 100) << desloc;
    }
    return cor;
}

// Escreve o texto quebrado em até `maximo` linhas, alinhado à esquerda, e
// devolve o y seguinte.
class Escritor {
public:
    Escritor(lgfx::LGFXBase& g, uint32_t fundo) : _g(g), _fundo(fundo) {
        g.setTextDatum(lgfx::textdatum_t::top_left);
    }
    ~Escritor() { _g.unloadFont(); }

    int largura(const std::string& s) const { return _g.textWidth(s.c_str()); }
    void fonte(const uint8_t* f) { _g.loadFont(f); }

    std::vector<std::string> quebrar(const std::string& texto, int larguraMax, size_t maximo) const {
        const Medidor medir = [this](const std::string& s) { return largura(s); };
        auto linhas = quebrarLinhas(texto, larguraMax, medir);
        limitarLinhas(linhas, maximo, larguraMax, medir);
        return linhas;
    }
    int linhas(const std::vector<std::string>& ls, int x, int y, uint32_t cor) {
        _g.setTextColor(cor, _fundo);
        for (const auto& l : ls) {
            _g.drawString(l.c_str(), x, y);
            y += _g.fontHeight();
        }
        return y;
    }
    int texto(const std::string& s, int x, int y, int larguraMax, size_t maximo, uint32_t cor) {
        if (s.empty()) return y + _g.fontHeight();  // reserva a linha
        return linhas(quebrar(s, larguraMax, maximo), x, y, cor);
    }

private:
    lgfx::LGFXBase& _g;
    uint32_t _fundo;
};

void desenharLogo(lgfx::LGFXBase& g, int x, int y, uint32_t fundo) {
    g.pushGrayscaleImage(x, y, LADO_LOGO, LADO_LOGO, LOGO_SPOTIFY, lgfx::grayscale_8bit, BRANCO,
                         fundo);
}

void desenharPausa(lgfx::LGFXBase& g, int x, int y) {
    g.fillRect(x, y, 4, 14, BRANCO);
    g.fillRect(x + 8, y, 4, 14, BRANCO);
}
constexpr int LARGURA_PAUSA = 20;  // com o espaço até o texto

std::string formatarTempo(int s) {
    const int resto = s % 60;
    return std::to_string(s / 60) + (resto < 10 ? ":0" : ":") + std::to_string(resto);
}

// Capa à esquerda; título, artista e aviso à direita.
void desenharCapa(lgfx::LGFXBase& g, const Quadro& q) {
    constexpr int RAIO = 4;
    const int y0 = (g.height() - LADO_CAPA) / 2;
    if (q.capa && q.capa->pixels.size() == static_cast<size_t>(LADO_CAPA) * LADO_CAPA) {
        g.pushImage(MARGEM, y0, LADO_CAPA, LADO_CAPA,
                    reinterpret_cast<const lgfx::rgb565_t*>(q.capa->pixels.data()));
        // Arredonda os cantos com a cor do fundo.
        for (int y = 0; y < RAIO; ++y) {
            for (int x = 0; x < RAIO; ++x) {
                const float dx = RAIO - x - 0.5f, dy = RAIO - y - 0.5f;
                if (dx * dx + dy * dy <= RAIO * RAIO) continue;
                for (int cx : {MARGEM + x, MARGEM + LADO_CAPA - 1 - x}) {
                    g.drawPixel(cx, y0 + y, q.cor);
                    g.drawPixel(cx, y0 + LADO_CAPA - 1 - y, q.cor);
                }
            }
        }
    } else {
        g.fillRoundRect(MARGEM, y0, LADO_CAPA, LADO_CAPA, RAIO, brancoSobre(q.cor, 10));
    }

    const int x = 2 * MARGEM + LADO_CAPA;
    const int largura = g.width() - x - 12;
    Escritor e(g, q.cor);
    e.fonte(FONTE_MEDIA);
    int y = e.texto(q.titulo, x, y0 - 4, largura, 3, BRANCO) + 4;
    e.fonte(FONTE_LEVE);
    y = e.texto(q.artista, x, y, largura, 2, brancoSobre(q.cor, 75)) + 10;
    y = e.texto(q.atual, x, y, largura, 1, brancoSobre(q.cor, 60));
    if (!q.proxima.empty()) e.texto(q.proxima, x, y, largura, 1, brancoSobre(q.cor, 60));
    const int base = y0 + LADO_CAPA - LADO_LOGO;
    desenharLogo(g, x, base, q.cor);
    if (q.pausado) desenharPausa(g, x + LADO_LOGO + 14, base + 5);
}

// Código à esquerda, instruções à direita e o aviso, se houver, no fim.
void desenharQr(lgfx::LGFXBase& g, const Quadro& q) {
    Escritor e(g, q.cor);
    e.fonte(FONTE_VERSO);
    e.texto(q.titulo, MARGEM, 10, g.width() - 2 * MARGEM, 1, BRANCO);

    const int y0 = g.height() - LADO_QR - 16;
    g.fillRect(MARGEM, y0, LADO_QR, LADO_QR, 0xFFFFFFu);
    g.qrcode(q.qr.c_str(), MARGEM + BORDA_QR, y0 + BORDA_QR, LADO_QR - 2 * BORDA_QR);

    e.fonte(FONTE_LEVE);
    const int x = MARGEM + LADO_QR + 16;
    const int largura = g.width() - x - 10;
    int y = y0;
    for (const auto& texto : q.linhas) y = e.texto(texto, x, y, largura, 4, BRANCO) + 9;
    if (!q.proxima.empty()) e.texto(q.proxima, x, y, largura, 3, ALERTA);
}

}  // namespace

void desenharVersos(lgfx::LGFXBase& g, const Quadro& q, int y0) {
    g.fillRect(0, y0, g.width(), ALTURA_VERSOS, q.cor);
    const int largura = g.width() - 2 * MARGEM;
    const uint32_t apagado = brancoSobre(q.cor, 55);
    Escritor e(g, q.cor);

    if (q.estilo == Quadro::Texto) {
        e.fonte(FONTE_LEVE);
        int y = e.texto(q.proxima, MARGEM, y0 + 12, largura, 1, apagado) + 6;
        e.fonte(FONTE_VERSO);
        for (const auto& l : q.linhas) {
            y = e.texto(l, MARGEM, y, largura, 1, BRANCO) + 1;
        }
        return;
    }
    if (q.estilo == Quadro::Aviso) {
        e.fonte(FONTE_MEDIA);
        const int y = e.texto(q.atual, MARGEM, y0 + 60, largura, 3, BRANCO) + 8;
        e.fonte(FONTE_VERSO);
        e.texto(q.proxima, MARGEM, y, largura, 2, apagado);
        return;
    }

    e.fonte(FONTE_VERSO);
    int y = e.texto(q.anterior, MARGEM, y0 + 16, largura, 1, apagado) + 8;
    // Se não couber na fonte grande, usa a média.
    const std::string atual = q.atual.empty() ? "♪" : q.atual;
    e.fonte(FONTE_GRANDE);
    auto linhas = e.quebrar(atual, largura, MAX_LINHAS_GRANDE + 1);
    if (linhas.size() > MAX_LINHAS_GRANDE) {
        e.fonte(FONTE_MEDIA);
        linhas = e.quebrar(atual, largura, MAX_LINHAS_MEDIA);
    }
    y = e.linhas(linhas, MARGEM, y, BRANCO) + 10;
    e.fonte(FONTE_VERSO);
    e.texto(q.proxima, MARGEM, y, largura, 1, apagado);
}

void desenharRodape(lgfx::LGFXBase& g, const Quadro& q) {
    g.fillRect(0, ALTURA_VERSOS, g.width(), g.height() - ALTURA_VERSOS, q.cor);
    const uint32_t claro = brancoSobre(q.cor, 75);
    Escritor e(g, q.cor);

    // Primeira linha: pausa, música, artista e logo.
    const int y = ALTURA_VERSOS + 6;
    const int fim = g.width() - MARGEM - LADO_LOGO;
    desenharLogo(g, fim, y - 1, q.cor);
    int x = MARGEM;
    if (q.pausado) {
        desenharPausa(g, x, y + 4);
        x += LARGURA_PAUSA;
    }
    e.fonte(FONTE_FORTE);
    const auto titulo = e.quebrar(q.titulo, fim - 12 - x, 1);
    e.linhas(titulo, x, y, BRANCO);
    if (!titulo.empty()) x += e.largura(titulo[0]);
    e.fonte(FONTE_LEVE);
    if (!q.artista.empty() && fim - 12 - x > 60) {
        x += 5;
        e.texto("· " + q.artista, x, y, fim - 12 - x, 1, claro);
    }

    // Segunda linha: tempo, barra e duração.
    const int y2 = ALTURA_VERSOS + 36;
    const std::string total = formatarTempo(q.duracaoS);
    const int larguraTempo = std::max(e.largura(total), e.largura("0:00"));
    e.linhas({formatarTempo(q.posicaoS)}, MARGEM, y2, claro);
    e.linhas({total}, g.width() - MARGEM - e.largura(total), y2, claro);
    const int inicio = MARGEM + larguraTempo + 14;
    const int largura = g.width() - 2 * inicio;
    const int feito = largura * std::min(q.posicaoS, q.duracaoS) / std::max(1, q.duracaoS);
    const int yBarra = y2 + g.fontHeight() / 2 - 2;
    g.fillRoundRect(inicio, yBarra, largura, 4, 2, brancoSobre(q.cor, 22));
    if (feito >= 4) g.fillRoundRect(inicio, yBarra, feito, 4, 2, BRANCO);
}

void desenharQuadro(lgfx::LGFXBase& g, const Quadro& q) {
    g.startWrite();
    g.fillScreen(q.cor);
    switch (q.estilo) {
        case Quadro::Capa: desenharCapa(g, q); break;
        case Quadro::Qr: desenharQr(g, q); break;
        default:
            desenharVersos(g, q, 0);
            if (q.duracaoS > 0) desenharRodape(g, q);
    }
    g.endWrite();
}
