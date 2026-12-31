#pragma once
#include <cstddef>

#include "../src/quadro.hpp"

// Telas de exemplo do simulador. Textos próprios (não são letras de música), para
// exercitar acentos, quebra de linha, troca de fonte e os três estilos.
inline const Quadro DEMO[] = {
    {Quadro::Karaoke, "Teste de Acentuação", "Spotify Letras", "", "Olá, coração!", "àáâã ç éê í óôõ úü"},
    {Quadro::Karaoke, "Teste de Acentuação", "Spotify Letras", "Olá, coração!", "àáâã ç éê í óôõ úü",
     "ÀÁÂÃ Ç ÉÊ Í ÓÔÕ ÚÜ"},
    {Quadro::Karaoke, "Teste de Quebra", "Spotify Letras", "ÀÁÂÃ Ç ÉÊ Í ÓÔÕ ÚÜ",
     "Esta frase é comprida e precisa ocupar mais de uma linha", "♪"},
    {Quadro::Karaoke, "Pausa instrumental", "Spotify Letras",
     "Esta frase é comprida e precisa ocupar mais de uma linha", "",
     "“Aspas”, reticências… e travessão —"},
    {Quadro::Karaoke, "Um título bem comprido para testar o corte no cabeçalho", "Spotify Letras", "♪",
     "Quando o verso é realmente muito longo, a tela troca para uma fonte menor e "
     "ainda assim mantém tudo legível",
     "Fim da demonstração"},
    {Quadro::Aviso, "Letras", "", "", "Conectando ao Wi-Fi...", "Rede não encontrada"},
    {Quadro::Texto, "Letra sem sincronia", "Artista", "", "", "sem sincronia",
     {"Primeira linha de exemplo", "Segunda linha de exemplo", "Terceira, com acentuação",
      "Quarta linha, que é comprida demais e por isso termina cortada", "Quinta linha",
      "Sexta linha", "Sétima linha"}},
    {Quadro::Karaoke, "Música pausada", "Artista", "Linha anterior", "Linha atual",
     "Próxima linha", {}, true},
};
inline constexpr size_t DEMO_TOTAL = sizeof(DEMO) / sizeof(DEMO[0]);
