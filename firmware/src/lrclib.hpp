#pragma once
#include <functional>
#include <string>

#include "letra.hpp"

struct Musica {
    std::string titulo;
    std::string artista;
    int duracaoS = 0;
};

struct RespostaHttp {
    int status = 0;  // 0 = falha de rede
    std::string corpo;
};
// Faz um GET. Recebida de fora para a busca poder ser testada no PC.
using HttpGet = std::function<RespostaHttp(const std::string& url)>;

struct ResultadoBusca {
    enum Tipo { Achou, Instrumental, NaoAchou, Falha } tipo = NaoAchou;
    Letra letra;
};

// Tira "(feat. X)", "- Remastered 2003" e similares. Só reconhece palavras
// inteiras: "Olive" não conta como "live".
std::string limparTitulo(const std::string& titulo);

std::string codificarUrl(const std::string& texto);

// Procura com o título original e depois com o limpo. Prefere letra sincronizada
// de duração compatível; sem ela, usa o texto simples.
ResultadoBusca buscarLetra(const Musica& musica, const HttpGet& get);
