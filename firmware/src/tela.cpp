#include "tela.hpp"

#include <vector>

#include "fontes.hpp"
#include "texto.hpp"

namespace {

constexpr int MARGEM = 16;
constexpr int MARGEM_CABECALHO = 40;  // reserva o canto para o símbolo de pausa
constexpr size_t MAX_LINHAS_GRANDE = 3;
constexpr size_t MAX_LINHAS_MEDIA = 5;

constexpr int LADO_QR = 256;  // com a borda branca
constexpr int BORDA_QR = 14;

constexpr uint32_t FUNDO = 0x000000u;
constexpr uint32_t CINZA = 0x8C8C8Cu;
constexpr uint32_t CINZA_ESCURO = 0x303030u;
constexpr uint32_t BRANCO = 0xE8E8E8u;
constexpr uint32_t DESTAQUE = 0x1ED760u;
constexpr uint32_t ALERTA = 0xFFB74Du;

// Carrega a fonte e devolve o texto quebrado e limitado a `maximo` linhas.
std::vector<std::string> preparar(lgfx::LGFXBase& g, const uint8_t* fonte,
                                  const std::string& texto, size_t maximo,
                                  int margem = MARGEM) {
    g.loadFont(fonte);
    const int largura = g.width() - 2 * margem;
    const Medidor medir = [&g](const std::string& s) { return (int)g.textWidth(s.c_str()); };
    auto linhas = quebrarLinhas(texto, largura, medir);
    limitarLinhas(linhas, maximo, largura, medir);
    return linhas;
}

void escrever(lgfx::LGFXBase& g, const std::vector<std::string>& linhas, int y, uint32_t cor) {
    g.setTextColor(cor, FUNDO);
    g.setTextDatum(lgfx::textdatum_t::top_center);
    for (const auto& linha : linhas) {
        g.drawString(linha.c_str(), g.width() / 2, y);
        y += g.fontHeight();
    }
}

// Código à esquerda, instruções à direita e o aviso, se houver, no fim.
void desenharQr(lgfx::LGFXBase& g, const Quadro& q, int topo) {
    const int y0 = topo + (g.height() - topo - LADO_QR) / 2;
    g.fillRect(MARGEM, y0, LADO_QR, LADO_QR, 0xFFFFFFu);
    g.qrcode(q.qr.c_str(), MARGEM + BORDA_QR, y0 + BORDA_QR, LADO_QR - 2 * BORDA_QR);

    g.loadFont(FONTE_PEQUENA);
    g.setTextDatum(lgfx::textdatum_t::top_left);
    const int x = MARGEM + LADO_QR + MARGEM;
    const int largura = g.width() - x - 8;
    const Medidor medir = [&g](const std::string& s) { return (int)g.textWidth(s.c_str()); };
    int y = y0;
    const auto paragrafo = [&](const std::string& texto, uint32_t cor) {
        g.setTextColor(cor, FUNDO);
        for (const auto& linha : quebrarLinhas(texto, largura, medir)) {
            g.drawString(linha.c_str(), x, y);
            y += g.fontHeight();
        }
        y += 8;
    };
    for (const auto& texto : q.linhas) paragrafo(texto, BRANCO);
    if (!q.proxima.empty()) paragrafo(q.proxima, ALERTA);
}

}  // namespace

void desenharQuadro(lgfx::LGFXBase& g, const Quadro& q) {
    g.startWrite();
    g.fillScreen(FUNDO);

    // Cabeçalho: música e artista em uma linha.
    std::string cabecalho = q.titulo;
    if (!q.artista.empty()) cabecalho += " — " + q.artista;
    escrever(g, preparar(g, FONTE_PEQUENA, cabecalho, 1, MARGEM_CABECALHO), 10, CINZA);
    if (q.pausado) {
        g.fillRect(MARGEM, 13, 5, 17, BRANCO);
        g.fillRect(MARGEM + 10, 13, 5, 17, BRANCO);
    }
    const int topo = 10 + g.fontHeight() + 8;
    g.drawFastHLine(MARGEM, topo, g.width() - 2 * MARGEM, CINZA_ESCURO);

    if (q.estilo == Quadro::Qr) {
        desenharQr(g, q, topo);
        g.unloadFont();
        g.endWrite();
        return;
    }

    // Vizinhas: a próxima fica no rodapé e a anterior logo abaixo do cabeçalho.
    const int alturaPequena = g.fontHeight();
    const int yAnterior = topo + 12;
    const int yProxima = g.height() - alturaPequena - 12;
    escrever(g, preparar(g, FONTE_PEQUENA, q.anterior, 1), yAnterior, CINZA);
    escrever(g, preparar(g, FONTE_PEQUENA, q.proxima, 1), yProxima, CINZA);

    if (q.estilo == Quadro::Texto) {
        std::vector<std::string> linhas;
        for (const auto& linha : q.linhas) {
            const auto uma = preparar(g, FONTE_PEQUENA, linha, 1);
            linhas.insert(linhas.end(), uma.begin(), uma.end());
        }
        escrever(g, linhas, yAnterior, BRANCO);
        g.unloadFont();
        g.endWrite();
        return;
    }

    // Linha atual, centralizada no espaço que sobra. Se não couber na fonte
    // grande, usa a média.
    const std::string atual = q.atual.empty() ? "♪" : q.atual;
    auto linhas = preparar(g, FONTE_GRANDE, atual, MAX_LINHAS_GRANDE + 1);
    if (linhas.size() > MAX_LINHAS_GRANDE) {
        linhas = preparar(g, FONTE_MEDIA, atual, MAX_LINHAS_MEDIA);
    }
    const int inicio = yAnterior + alturaPequena;
    const int altura = (int)linhas.size() * g.fontHeight();
    escrever(g, linhas, inicio + (yProxima - inicio - altura) / 2,
             q.estilo == Quadro::Aviso ? BRANCO : DESTAQUE);

    g.unloadFont();
    g.endWrite();
}
