// Testes da quebra de linha. Medidor simples: cada caractere vale 10 px.
#include <cstdio>

#include "../src/texto.hpp"

static int falhas = 0;

static int medir(const std::string& s) {
    int n = 0;
    for (unsigned char c : s) n += (c & 0xC0) != 0x80;
    return n * 10;
}

static void conferir(const char* nome, const std::vector<std::string>& obtido,
                     const std::vector<std::string>& esperado) {
    const bool ok = obtido == esperado;
    printf("%s %s\n", ok ? "ok   " : "FALHA", nome);
    if (ok) return;
    ++falhas;
    for (const auto& l : obtido) printf("      obtido: [%s]\n", l.c_str());
}

int main() {
    using L = std::vector<std::string>;
    conferir("vazio", quebrarLinhas("", 100, medir), L{});
    conferir("so espacos", quebrarLinhas("   ", 100, medir), L{});
    conferir("cabe exato", quebrarLinhas("coração ok", 100, medir), L{"coração ok"});
    conferir("quebra no espaco", quebrarLinhas("coração bom", 100, medir), L{"coração", "bom"});
    conferir("espacos repetidos", quebrarLinhas("  a   b ", 100, medir), L{"a b"});
    conferir("palavra longa nao parte acento", quebrarLinhas("ãããããã", 40, medir),
             L{"ãããã", "ãã"});
    conferir("palavra longa apos outra", quebrarLinhas("oi ãéíóú fim", 40, medir),
             L{"oi", "ãéíó", "ú", "fim"});
    conferir("largura minima nao trava", quebrarLinhas("ção", 5, medir), L{"ç", "ã", "o"});

    L linhas{"um dois", "três", "quatro"};
    limitarLinhas(linhas, 3, 70, medir);
    conferir("limite nao alcancado", linhas, L{"um dois", "três", "quatro"});
    limitarLinhas(linhas, 1, 70, medir);
    conferir("reticencias cabem na largura", linhas, L{"um doi…"});
    L acento{"coração", "x"};
    limitarLinhas(acento, 1, 60, medir);
    conferir("corte preserva UTF-8", acento, L{"coraç…"});

    printf(falhas ? "\n%d falha(s)\n" : "\ntodos passaram\n", falhas);
    return falhas != 0;
}
