#include "estado.hpp"

#include <algorithm>

namespace {
constexpr int LINHAS_DE_TEXTO = 7;
}

int64_t Estado::posicaoMs(int64_t agoraMs) const {
    int64_t ms = faixa.progressoMs;
    if (faixa.tocando) ms += agoraMs - lidoEmMs;
    return faixa.duracaoMs > 0 ? std::min(ms, faixa.duracaoMs) : ms;
}

Quadro montarQuadro(const Estado& e, int64_t agoraMs, int ajusteMs) {
    Quadro q;
    q.estilo = Quadro::Aviso;
    q.proxima = e.detalhe;
    if (!e.comMusica()) {
        q.titulo = "Letras";
        switch (e.fase) {
            case Fase::SemWifi: q.atual = "Conectando ao Wi-Fi..."; break;
            case Fase::Login: q.atual = "Entre no Spotify"; break;
            case Fase::Parado: q.atual = "Nada tocando"; break;
            default: q.atual = "Sem acesso ao Spotify"; break;
        }
        return q;
    }

    q.titulo = e.faixa.titulo;
    q.artista = e.faixa.artistas;
    q.pausado = !e.faixa.tocando;
    const bool temVersos = e.letra && !e.letra->versos.empty();
    if (e.fase != Fase::ComLetra || !temVersos) {
        switch (e.fase) {
            case Fase::Buscando: q.atual = "Buscando letra..."; break;
            case Fase::Instrumental: q.atual = "Instrumental"; break;
            case Fase::ErroLetra: q.atual = "Falha ao buscar a letra"; break;
            default: q.atual = "Letra não encontrada"; break;
        }
        return q;
    }

    const auto& versos = e.letra->versos;
    const int total = static_cast<int>(versos.size());
    const int i = e.letra->indiceEm(e.posicaoMs(agoraMs) + ajusteMs);
    if (!e.letra->sincronizada) {
        q.estilo = Quadro::Texto;
        q.proxima = "sem sincronia";
        const int primeira =
            std::max(0, std::min(i - LINHAS_DE_TEXTO / 2, total - LINHAS_DE_TEXTO));
        for (int n = primeira; n < std::min(total, primeira + LINHAS_DE_TEXTO); ++n) {
            q.linhas.push_back(versos[n].texto);
        }
        return q;
    }
    const auto verso = [&](int n) { return n >= 0 && n < total ? versos[n].texto : ""; };
    q.estilo = Quadro::Karaoke;
    q.anterior = verso(i - 1);
    q.atual = verso(i);
    q.proxima = verso(i + 1);
    return q;
}
