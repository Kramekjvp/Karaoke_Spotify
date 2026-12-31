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
    if (e.fase == Fase::Portal) {
        q.estilo = Quadro::Qr;
        q.titulo = "Configurar o aparelho";
        // Nome e senha são gerados só com letras e números; não precisam de escape.
        q.qr = "WIFI:T:WPA;S:" + e.redePonto + ";P:" + e.senhaPonto + ";;";
        q.linhas = {"1. Leia o código para entrar na rede " + e.redePonto,
                    "Senha: " + e.senhaPonto, "2. Acesse 192.168.4.1"};
        return q;
    }
    if (e.fase == Fase::Login && !e.endereco.empty()) {
        q.estilo = Quadro::Qr;
        q.titulo = "Entre no Spotify";
        q.qr = "http://" + e.endereco + "/";
        q.linhas = {"1. Use o mesmo Wi-Fi no celular", "2. Leia o código e autorize",
                    "Ou acesse " + e.endereco};
        return q;
    }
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
