#include "letra.hpp"

#include <algorithm>

namespace {

std::string aparar(const std::string& s) {
    const char* espacos = " \t\r\n";
    const size_t a = s.find_first_not_of(espacos);
    if (a == std::string::npos) return "";
    return s.substr(a, s.find_last_not_of(espacos) - a + 1);
}

template <typename F>
void paraCadaLinha(const std::string& texto, F f) {
    for (size_t i = 0; i < texto.size();) {
        size_t fim = texto.find('\n', i);
        if (fim == std::string::npos) fim = texto.size();
        f(texto.substr(i, fim - i));
        i = fim + 1;
    }
}

// Lê de `minimo` a `maximo` dígitos a partir de `i`, que avança. -1 se não houver.
int lerDigitos(const std::string& s, size_t& i, int minimo, int maximo, int* lidos = nullptr) {
    int valor = 0, n = 0;
    while (n < maximo && i < s.size() && s[i] >= '0' && s[i] <= '9') {
        valor = valor * 10 + (s[i++] - '0');
        ++n;
    }
    if (lidos) *lidos = n;
    return n < minimo ? -1 : valor;
}

// Lê uma marcação "[mm:ss.fff]" em `i`. Se for válida, avança e devolve os ms.
int64_t lerMarcacao(const std::string& s, size_t& i) {
    size_t p = i;
    if (p >= s.size() || s[p++] != '[') return -1;
    const int minutos = lerDigitos(s, p, 1, 4);
    if (minutos < 0 || p >= s.size() || s[p++] != ':') return -1;
    const int segundos = lerDigitos(s, p, 2, 2);
    if (segundos < 0) return -1;
    int fracao = 0;
    if (p < s.size() && (s[p] == '.' || s[p] == ':')) {
        int n = 0;
        fracao = lerDigitos(s, ++p, 1, 3, &n);
        if (fracao < 0) return -1;
        for (; n < 3; ++n) fracao *= 10;
    }
    if (p >= s.size() || s[p++] != ']') return -1;
    i = p;
    return minutos * 60000LL + segundos * 1000LL + fracao;
}

}  // namespace

int Letra::indiceEm(int64_t ms) const {
    const auto it = std::upper_bound(versos.begin(), versos.end(), ms,
                                     [](int64_t t, const Verso& v) { return t < v.ms; });
    return static_cast<int>(it - versos.begin()) - 1;
}

Letra lerLrc(const std::string& lrc) {
    Letra letra;
    letra.sincronizada = true;
    paraCadaLinha(lrc, [&](const std::string& linha) {
        std::vector<int64_t> tempos;  // uma linha repetida pode ter vários
        size_t i = 0;
        for (;;) {
            while (i < linha.size() && linha[i] == ' ') ++i;
            const int64_t ms = lerMarcacao(linha, i);
            if (ms < 0) break;
            tempos.push_back(ms);
        }
        const std::string texto = aparar(linha.substr(i));
        for (int64_t ms : tempos) letra.versos.push_back({ms, texto});
    });
    std::stable_sort(letra.versos.begin(), letra.versos.end(),
                     [](const Verso& a, const Verso& b) { return a.ms < b.ms; });
    return letra;
}

Letra lerTextoSimples(const std::string& texto, int64_t duracaoMs) {
    Letra letra;
    paraCadaLinha(texto, [&](const std::string& linha) {
        std::string t = aparar(linha);
        if (!t.empty()) letra.versos.push_back({0, std::move(t)});
    });
    const int64_t total = static_cast<int64_t>(letra.versos.size());
    for (int64_t i = 0; i < total; ++i) {
        letra.versos[i].ms = duracaoMs > 0 ? i * duracaoMs / total : i * 3000;
    }
    return letra;
}
