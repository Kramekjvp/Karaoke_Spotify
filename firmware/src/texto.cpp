#include "texto.hpp"

namespace {

// Posição do próximo caractere UTF-8 a partir de `i`.
size_t proximo(const std::string& s, size_t i) {
    ++i;
    while (i < s.size() && (static_cast<unsigned char>(s[i]) & 0xC0) == 0x80) ++i;
    return i;
}

void removerUltimo(std::string& s) {
    while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0) == 0x80) s.pop_back();
    if (!s.empty()) s.pop_back();
}

std::vector<std::string> palavras(const std::string& texto) {
    std::vector<std::string> saida;
    std::string atual;
    for (char c : texto) {
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            if (!atual.empty()) saida.push_back(std::move(atual));
            atual.clear();
        } else {
            atual += c;
        }
    }
    if (!atual.empty()) saida.push_back(std::move(atual));
    return saida;
}

}  // namespace

std::vector<std::string> quebrarLinhas(const std::string& texto, int largura,
                                       const Medidor& medir) {
    std::vector<std::string> linhas;
    std::string linha;
    for (const std::string& palavra : palavras(texto)) {
        const std::string tentativa = linha.empty() ? palavra : linha + " " + palavra;
        if (medir(tentativa) <= largura) {
            linha = tentativa;
            continue;
        }
        if (!linha.empty()) linhas.push_back(linha);
        linha.clear();
        // Palavra maior que a linha inteira: corta caractere por caractere.
        for (size_t i = 0; i < palavra.size();) {
            const size_t fim = proximo(palavra, i);
            const std::string letra = palavra.substr(i, fim - i);
            if (!linha.empty() && medir(linha + letra) > largura) {
                linhas.push_back(linha);
                linha.clear();
            }
            linha += letra;
            i = fim;
        }
    }
    if (!linha.empty()) linhas.push_back(linha);
    return linhas;
}

void limitarLinhas(std::vector<std::string>& linhas, size_t maximo, int largura,
                   const Medidor& medir) {
    if (maximo == 0 || linhas.size() <= maximo) return;
    linhas.resize(maximo);
    std::string& ultima = linhas.back();
    while (!ultima.empty() && medir(ultima + "…") > largura) removerUltimo(ultima);
    while (!ultima.empty() && ultima.back() == ' ') ultima.pop_back();
    ultima += "…";
}
