#pragma once
#include <string>

#include "http.hpp"
#include "letra.hpp"

struct Musica {
    std::string titulo;
    std::string artista;
    int duracaoS = 0;
};

struct ResultadoBusca {
    enum Tipo { Achou, Instrumental, NaoAchou, Falha } tipo = NaoAchou;
    Letra letra;
};

// Tira "(feat. X)", "- Remastered 2003" e similares. Só reconhece palavras
// inteiras: "Olive" não conta como "live".
std::string limparTitulo(const std::string& titulo);

// Procura com o título original e depois com o limpo. Prefere letra sincronizada
// de duração compatível; sem ela, usa o texto simples.
ResultadoBusca buscarLetra(const Musica& musica, const Http& http);
