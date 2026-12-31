#pragma once
#include "tela.hpp"

// Textos próprios (não são letras de música), escolhidos para exercitar acentos,
// quebra de linha, troca de fonte e pausa instrumental.
inline const Quadro DEMO[] = {
    {"Teste de Acentuação", "Spotify Letras", "", "Olá, coração!", "àáâã ç éê í óôõ úü"},
    {"Teste de Acentuação", "Spotify Letras", "Olá, coração!", "àáâã ç éê í óôõ úü",
     "ÀÁÂÃ Ç ÉÊ Í ÓÔÕ ÚÜ"},
    {"Teste de Quebra", "Spotify Letras", "ÀÁÂÃ Ç ÉÊ Í ÓÔÕ ÚÜ",
     "Esta frase é comprida e precisa ocupar mais de uma linha", "♪"},
    {"Pausa instrumental", "Spotify Letras",
     "Esta frase é comprida e precisa ocupar mais de uma linha", "",
     "“Aspas”, reticências… e travessão —"},
    {"Um título bem comprido para testar o corte no cabeçalho", "Spotify Letras", "♪",
     "Quando o verso é realmente muito longo, a tela troca para uma fonte menor e "
     "ainda assim mantém tudo legível",
     "Fim da demonstração"},
};
inline constexpr size_t DEMO_TOTAL = sizeof(DEMO) / sizeof(DEMO[0]);
