// Testes de leitura do LRC, busca no LRCLIB (com respostas falsas) e estados.
#include <map>

#include "../src/estado.hpp"
#include "conferir.hpp"

using Respostas = std::map<std::string, RespostaHttp>;

// Responde conforme o trecho encontrado no endereço; o resto é 404.
static HttpGet falso(const Respostas& respostas, int* chamadas = nullptr) {
    return [=](const std::string& url) -> RespostaHttp {
        if (chamadas) ++*chamadas;
        for (const auto& par : respostas) {
            if (url.find(par.first) != std::string::npos) return par.second;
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

static void testarEstados() {
    Estado e;
    e.detalhe = "motivo";
    const Quadro semWifi = montarQuadro(e, 0);
    conferir("estado: sem wifi mostra motivo", semWifi.proxima == "motivo");

    e.musica = {"T", "A", 100};
    e.fase = Fase::Buscando;
    const Quadro buscando = montarQuadro(e, 0);
    e.fase = Fase::SemLetra;
    conferir("estado: fim da busca muda a tela", montarQuadro(e, 0) != buscando);

    e.fase = Fase::ComLetra;
    e.letra = std::make_shared<const Letra>(lerLrc("[00:01.00]um\n[00:02.00]\n[00:03.00]tres"));
    e.inicioMs = 5000;
    Quadro q = montarQuadro(e, 5500);
    conferir("estado: antes do primeiro verso", q.atual.empty() && q.proxima == "um");
    q = montarQuadro(e, 7000);
    conferir("estado: pausa no meio", q.anterior == "um" && q.atual.empty() && q.proxima == "tres");
    conferir("estado: mesma linha nao redesenha", montarQuadro(e, 7100) == q);
    q = montarQuadro(e, 99999);
    conferir("estado: ultimo verso", q.atual == "tres" && q.proxima.empty());

    std::string texto;
    for (int i = 0; i < 20; ++i) texto += "l" + std::to_string(i) + "\n";
    e.letra = std::make_shared<const Letra>(lerTextoSimples(texto, 100000));
    e.inicioMs = 0;
    q = montarQuadro(e, 0);
    conferir("estado: texto comeca no topo",
             q.estilo == Quadro::Texto && q.linhas.size() == 7 && q.linhas[0] == "l0");
    q = montarQuadro(e, 50000);
    conferir("estado: texto rola", q.linhas[3] == "l10");
    q = montarQuadro(e, 99999);
    conferir("estado: texto para no fim", q.linhas.size() == 7 && q.linhas[6] == "l19");
}

int main() {
    testarLrc();
    testarTitulo();
    testarBusca();
    testarEstados();
    return resumo();
}
