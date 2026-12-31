#pragma once
#include <string>
#include <vector>

// O que aparece na tela em um dado momento.
struct Quadro {
    enum Estilo {
        Karaoke,  // linha atual em destaque, com a anterior e a próxima
        Aviso,    // mensagem do aparelho
        Texto,    // letra sem sincronia: várias linhas, nenhuma em destaque
        Qr        // QR code com instruções ao lado
    } estilo = Karaoke;
    std::string titulo;
    std::string artista;
    std::string anterior;
    std::string atual;  // no estilo Karaoke, vazio = pausa instrumental (♪)
    std::string proxima;
    std::vector<std::string> linhas = {};  // nos estilos Texto e Qr
    bool pausado = false;
    std::string qr = {};  // conteúdo do código, no estilo Qr

    bool operator==(const Quadro& o) const {
        return estilo == o.estilo && titulo == o.titulo && artista == o.artista &&
               anterior == o.anterior && atual == o.atual && proxima == o.proxima &&
               linhas == o.linhas && pausado == o.pausado && qr == o.qr;
    }
    bool operator!=(const Quadro& o) const { return !(*this == o); }
};
