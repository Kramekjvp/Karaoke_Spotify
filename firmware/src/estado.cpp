#include "estado.hpp"

#include <algorithm>

namespace {
constexpr int LINHAS_DE_TEXTO = 7;
}

Quadro montarQuadro(const Estado& e, int64_t agoraMs) {
    Quadro q;
    q.estilo = Quadro::Aviso;
    if (e.fase == Fase::SemWifi) {
        q.titulo = "Letras";
        q.atual = "Conectando ao Wi-Fi...";
        q.proxima = e.detalhe;
        return q;
    }

    q.titulo = e.musica.titulo;
    q.artista = e.musica.artista;
    switch (e.fase) {
        case Fase::Buscando: q.atual = "Buscando letra..."; return q;
        case Fase::Instrumental: q.atual = "Instrumental"; return q;
        case Fase::SemLetra: q.atual = "Letra não encontrada"; return q;
        case Fase::Erro:
            q.atual = "Falha ao buscar a letra";
            q.proxima = e.detalhe;
            return q;
        default: break;
    }
    if (!e.letra || e.letra->versos.empty()) {
        q.atual = "Letra não encontrada";
        return q;
    }

    const auto& versos = e.letra->versos;
    const int total = static_cast<int>(versos.size());
    const int i = e.letra->indiceEm(agoraMs - e.inicioMs);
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
