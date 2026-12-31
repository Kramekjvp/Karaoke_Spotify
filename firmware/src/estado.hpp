#pragma once
#include <memory>

#include "lrclib.hpp"
#include "quadro.hpp"

// Máquina de estados do aparelho. Os estados do Spotify (login, parado e
// pausado) entram na etapa 3.
enum class Fase { SemWifi, Buscando, ComLetra, Instrumental, SemLetra, Erro };

struct Estado {
    Fase fase = Fase::SemWifi;
    std::string detalhe;  // motivo de SemWifi ou Erro
    Musica musica;
    std::shared_ptr<const Letra> letra;  // só em ComLetra
    int64_t inicioMs = 0;                // relógio local no começo da música
};

// Decide o que mostrar no instante dado. A tela redesenha quando o resultado
// muda, então nenhuma troca de estado passa despercebida.
Quadro montarQuadro(const Estado& e, int64_t agoraMs);
