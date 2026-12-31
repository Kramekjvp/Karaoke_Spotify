// Testes de leitura do LRC, busca no LRCLIB (com respostas falsas).
#include <map>

#include "../src/lrclib.hpp"
#include "conferir.hpp"

using Respostas = std::map<std::string, RespostaHttp>;

// Responde conforme o trecho encontrado no endereço; o resto é 404.
static Http falso(const Respostas& respostas, int* chamadas = nullptr) {
    return [=](const PedidoHttp& pedido) -> RespostaHttp {
        if (chamadas) ++*chamadas;
        for (const auto& par : respostas) {
            if (pedido.url.find(par.first) != std::string::npos) return par.second;
        }
        return {404, "{}"};
    };
}

static std::string item(int duracao, const std::string& lrc, const std::string& simples) {
    const auto campo = [](const std::string& s) { return s.empty() ? "null" : "\"" + s + "\""; };
    return "{\"duration\":" + std::to_string(duracao) + ",\"instrumental\":false,\"syncedLyrics\":" +
           campo(lrc) + ",\"plainLyrics\":" + campo(simples) + "}";
}

static void testarLrc() {
    const Letra l = lerLrc("[ar:Alguém]\r\n[00:12.5] dois \r\n[00:05.00][01:00.123]refrão\n"
                           "[00:20]\nsem tempo\n[xx:10]ruim\n");
    conferir("lrc: total", l.versos.size() == 4);
    conferir("lrc: ordem e tempos", l.versos[0].ms == 5000 && l.versos[1].ms == 12500 &&
                                        l.versos[2].ms == 20000 && l.versos[3].ms == 60123);
    conferir("lrc: texto aparado", l.versos[1].texto == "dois");
    conferir("lrc: pausa mantida", l.versos[2].texto.empty());
    conferir("indice: antes, exato e depois",
             l.indiceEm(4999) == -1 && l.indiceEm(5000) == 0 && l.indiceEm(999999) == 3);
    conferir("lrc: vazio", lerLrc("").versos.empty() && Letra{}.indiceEm(10) == -1);
    const Letra s = lerTextoSimples("a\n\n b \nc\nd", 40000);
    conferir("simples: distribuido", !s.sincronizada && s.versos.size() == 4 &&
                                         s.versos[3].ms == 30000 && s.versos[1].texto == "b");
}

static void testarTitulo() {
    const std::map<std::string, std::string> casos{
        {"Garota de Ipanema - Remastered 2003", "Garota de Ipanema"},
        {"Umbrella (feat. JAY-Z)", "Umbrella"},
        {"Song - Olive Tree", "Song - Olive Tree"},
        {"Stay (With Me)", "Stay (With Me)"},
        {"Deus (Meditation)", "Deus (Meditation)"},
        {"Canção [Ao Vivo] (Parte 2)", "Canção (Parte 2)"},
        {"Medley - Parte 1 - Ao Vivo", "Medley - Parte 1"},
        {"Tema (Versão Acústica)", "Tema"},
        {"(Live)", "(Live)"},
        {"Aberto (sem fim", "Aberto (sem fim"},
    };
    for (const auto& c : casos) {
        conferir(("titulo: " + c.first).c_str(), limparTitulo(c.first) == c.second);
    }
    conferir("url", codificarUrl("São João & cia") == "S%C3%A3o%20Jo%C3%A3o%20%26%20cia");
}

static void testarBusca() {
    const Musica m{"Tema - Ao Vivo", "Artista", 100};
    int n = 0;
    auto r = buscarLetra(m, falso({{"/get", {200, item(100, "[00:01.00]oi", "oi")}}}, &n));
    conferir("busca: exata em uma consulta",
             r.tipo == ResultadoBusca::Achou && r.letra.sincronizada && n == 1);

    n = 0;
    r = buscarLetra(m, falso({{"/get?artist_name=Artista&track_name=Tema&",
                               {200, item(100, "[00:01.00]oi", "")}}}, &n));
    conferir("busca: segundo titulo e o limpo", r.letra.sincronizada && n == 2);

    r = buscarLetra(m, falso({{"/search", {200, "[" + item(150, "[00:01.00]longe", "longe") + "," +
                                                    item(103, "[00:01.00]perto", "") + "," +
                                                    item(101, "[00:01.00]melhor", "") + "]"}}}));
    conferir("busca: duracao mais proxima",
             r.letra.sincronizada && r.letra.versos[0].texto == "melhor");

    r = buscarLetra(m, falso({{"/search", {200, "[" + item(150, "[00:01.00]x", "a\\nb") + "]"}}}));
    conferir("busca: duracao errada vira texto simples",
             r.tipo == ResultadoBusca::Achou && !r.letra.sincronizada && r.letra.versos.size() == 2);

    r = buscarLetra(m, falso({{"/get", {200, item(100, "", "so texto")}},
                              {"/search", {200, "[" + item(100, "[00:01.00]sinc", "") + "]"}}}));
    conferir("busca: prefere sincronizada da pesquisa", r.letra.sincronizada);

    r = buscarLetra(m, falso({{"/get", {200, "{\"duration\":100,\"instrumental\":true}"}}}));
    conferir("busca: instrumental", r.tipo == ResultadoBusca::Instrumental);
    conferir("busca: nao achou", buscarLetra(m, falso({{"/search", {200, "[]"}}})).tipo ==
                                     ResultadoBusca::NaoAchou);
    conferir("busca: sem rede", buscarLetra(m, falso({{"/", {0, ""}}})).tipo ==
                                    ResultadoBusca::Falha);
    conferir("busca: json cortado", buscarLetra(m, falso({{"/get", {200, "{\"dura"}}})).tipo ==
                                        ResultadoBusca::Falha);
}

int main() {
    testarLrc();
    testarTitulo();
    testarBusca();
    return resumo();
}
