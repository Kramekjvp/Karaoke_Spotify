// Busca no LRCLIB real pelo PC, com o mesmo código do firmware e o curl do sistema.
//   ./buscar "Título" "Artista" segundos
#include <cstdio>
#include <cstdlib>

#include "../src/lrclib.hpp"

static RespostaHttp curl(const PedidoHttp& pedido) {
    // O endereço vem de codificarUrl: não contém aspas nem outros caracteres do shell.
    const std::string comando =
        "curl -sS -m 20 -A LetrasESP32/0.2 -w '%{http_code}' '" + pedido.url + "'";
    FILE* p = popen(comando.c_str(), "r");
    if (!p) return {};
    std::string s;
    char buf[4096];
    for (size_t n; (n = fread(buf, 1, sizeof buf, p)) > 0;) s.append(buf, n);
    if (pclose(p) != 0 || s.size() < 3) return {};
    const int status = std::atoi(s.substr(s.size() - 3).c_str());
    fprintf(stderr, "  %d, %zu bytes\n", status, s.size() - 3);
    return {status, s.substr(0, s.size() - 3)};
}

int main(int argc, char** argv) {
    if (argc < 4) {
        fprintf(stderr, "Uso: %s \"Titulo\" \"Artista\" segundos\n", argv[0]);
        return 2;
    }
    const auto r = buscarLetra({argv[1], argv[2], std::atoi(argv[3])}, curl);
    const char* tipos[] = {"achou", "instrumental", "nao achou", "falha"};
    printf("%s | sincronizada: %d | %zu versos\n", tipos[r.tipo], r.letra.sincronizada,
           r.letra.versos.size());
    return r.tipo == ResultadoBusca::Falha;
}
