#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct Verso {
    int64_t ms;
    std::string texto;  // vazio = pausa instrumental
};

struct Letra {
    bool sincronizada = false;  // falso = tempos estimados pela duração
    std::vector<Verso> versos;

    // Índice do verso no instante dado; -1 se a letra ainda não começou.
    int indiceEm(int64_t ms) const;
};

// Lê "[01:23.45] texto". Linhas sem marcação de tempo são ignoradas.
Letra lerLrc(const std::string& lrc);

// Distribui as linhas não vazias igualmente pela duração da música.
Letra lerTextoSimples(const std::string& texto, int64_t duracaoMs);
