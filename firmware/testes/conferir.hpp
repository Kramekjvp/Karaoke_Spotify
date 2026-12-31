#pragma once
#include <cstdio>

inline int falhas = 0;

inline void conferir(const char* nome, bool ok) {
    printf("%s %s\n", ok ? "ok   " : "FALHA", nome);
    falhas += !ok;
}

inline int resumo() {
    printf(falhas ? "\n%d falha(s)\n" : "\ntodos passaram\n", falhas);
    return falhas != 0;
}
