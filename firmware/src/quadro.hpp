#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "capa.hpp"

// O que aparece na tela em um dado momento.
struct Quadro {
    enum Estilo {
        Karaoke,  // verso atual em destaque, com o anterior e o próximo
        Aviso,    // mensagem do aparelho
        Texto,    // letra sem sincronia: várias linhas, nenhuma em destaque
        Capa,     // música sem letra: capa do álbum e informações
        Qr        // QR code com instruções ao lado
    } estilo = Karaoke;
    std::string titulo;
    std::string artista;
    std::string anterior;
    std::string atual;  // no estilo Karaoke, vazio = pausa instrumental (♪)
    std::string proxima;
    std::vector<std::string> linhas = {};  // só nos estilos Texto e Qr
    bool pausado = false;
    std::string qr = {};  // conteúdo do código, no estilo Qr
    uint32_t cor = COR_PADRAO;
    std::shared_ptr<const ::Capa> capa = {};  // só no estilo Capa
    int verso = -1;                           // índice do verso, no estilo Karaoke
    int posicaoS = 0;
    int duracaoS = 0;  // maior que zero = mostra o rodapé com a música e o tempo

    bool operator==(const Quadro& o) const {
        return posicaoS == o.posicaoS && pausado == o.pausado && mesmoSemRodape(o);
    }
    bool operator!=(const Quadro& o) const { return !(*this == o); }

    // Verdadeiro se a diferença, quando há, está só no rodapé.
    bool mesmoSemRodape(const Quadro& o) const {
        return mesmaMusica(o) && anterior == o.anterior && atual == o.atual &&
               proxima == o.proxima && linhas == o.linhas && qr == o.qr && verso == o.verso;
    }
    // Verdadeiro se `o` é o verso logo depois deste: a troca pode deslizar.
    bool avancaPara(const Quadro& o) const {
        return estilo == Karaoke && mesmaMusica(o) && o.verso == verso + 1;
    }

private:
    bool mesmaMusica(const Quadro& o) const {
        return estilo == o.estilo && titulo == o.titulo && artista == o.artista && cor == o.cor &&
               capa == o.capa && duracaoS == o.duracaoS;
    }
};
