#pragma once
#include <memory>

#include "letra.hpp"
#include "quadro.hpp"
#include "spotify.hpp"

// Máquina de estados do aparelho.
enum class Fase {
    SemWifi,
    Portal,       // configuração do Wi-Fi pelo celular
    Login,        // falta autorizar no Spotify
    Parado,       // nada tocando
    Buscando,     // música nova, letra a caminho
    ComLetra,     // sincronizada ou não
    Instrumental,
    SemLetra,
    ErroLetra,    // LRCLIB falhou; haverá nova tentativa
    ErroSpotify
};

struct Estado {
    Fase fase = Fase::SemWifi;
    std::string detalhe;  // explicação extra dos avisos
    std::string endereco;  // em Login: o IP do aparelho
    std::string redePonto, senhaPonto;  // em Portal
    Faixa faixa;
    int64_t lidoEmMs = 0;  // relógio local quando `faixa.progressoMs` foi lido
    std::shared_ptr<const Letra> letra;  // só em ComLetra
    std::shared_ptr<const Capa> capa;    // vazia até terminar de baixar

    // As fases que têm uma música na tela.
    bool comMusica() const { return fase >= Fase::Buscando && fase <= Fase::ErroLetra; }
    // Posição na música, estimada pelo relógio local entre uma consulta e outra.
    int64_t posicaoMs(int64_t agoraMs) const;
};

// Decide o que mostrar no instante dado. A tela redesenha quando o resultado
// muda, então nenhuma troca de estado passa despercebida.
// `ajusteMs` positivo adianta a letra; negativo atrasa.
Quadro montarQuadro(const Estado& e, int64_t agoraMs, int ajusteMs = 0);
