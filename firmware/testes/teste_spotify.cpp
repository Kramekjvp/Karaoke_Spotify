// Testes do cliente do Spotify, do controlador e das telas, com rede e relógio falsos.
#include <array>
#include <deque>

#include "../src/controlador.hpp"
#include "conferir.hpp"

static const char* TOCANDO = R"({"progress_ms":1500,"is_playing":true,"item":{
  "id":"abc","name":"Canção","duration_ms":200000,"available_markets":["BR","PT"],
  "artists":[{"name":"Primeira"},{"name":"Segundo"}],
  "album":{"name":"Disco","images":[{"url":"g","width":640},{"url":"m","width":300},
           {"url":"p","width":64}]}}})";

static RespostaHttp token(const std::string& access, const std::string& refresh = "") {
    std::string s = "{\"access_token\":\"" + access + "\",\"expires_in\":3600";
    if (!refresh.empty()) s += ",\"refresh_token\":\"" + refresh + "\"";
    return {200, s + "}"};
}

// Rede falsa: entrega as respostas na ordem e anota os pedidos.
struct Rede {
    std::deque<RespostaHttp> respostas;
    std::vector<PedidoHttp> pedidos;
    Http http() {
        return [this](const PedidoHttp& p) {
            pedidos.push_back(p);
            if (respostas.empty()) return RespostaHttp{};
            RespostaHttp r = respostas.front();
            respostas.pop_front();
            return r;
        };
    }
};

static void testarSpotify() {
    Rede rede;
    std::string guardado;
    Spotify s(rede.http(), "id", "velho+1", [&](const std::string& t) { guardado = t; });

    rede.respostas = {token("A1", "novo"), {200, TOCANDO}};
    Consulta c = s.consultar(0);
    conferir("spotify: faixa", c.tipo == Consulta::Ok && c.faixa.id == "abc" &&
                                   c.faixa.artista == "Primeira" &&
                                   c.faixa.artistas == "Primeira, Segundo" &&
                                   c.faixa.capaUrl == "m" && c.faixa.album == "Disco" &&
                                   c.faixa.duracaoMs == 200000 && c.faixa.progressoMs == 1500 &&
                                   c.faixa.tocando);
    conferir("spotify: pedido do token",
             rede.pedidos[0].formulario ==
                     "grant_type=refresh_token&refresh_token=velho%2B1&client_id=id" &&
                 rede.pedidos[0].autorizacao.empty());
    conferir("spotify: usa o access token", rede.pedidos[1].autorizacao == "Bearer A1");
    conferir("spotify: guarda token trocado", guardado == "novo");

    rede.pedidos.clear();
    rede.respostas = {{204, ""}};
    conferir("spotify: nada tocando, sem renovar",
             s.consultar(1000).tipo == Consulta::NadaTocando && rede.pedidos.size() == 1);

    guardado.clear();
    rede.pedidos.clear();
    rede.respostas = {token("A2"), {204, ""}};
    s.consultar(3600 * 1000);
    conferir("spotify: renova ao vencer, com o token novo",
             rede.pedidos.size() == 2 &&
                 rede.pedidos[0].formulario.find("refresh_token=novo&") != std::string::npos &&
                 guardado.empty());

    rede.pedidos.clear();
    rede.respostas = {{401, ""}, token("A3"), {200, TOCANDO}};
    conferir("spotify: 401 renova e repete", s.consultar(3601 * 1000).tipo == Consulta::Ok &&
                                                 rede.pedidos[2].autorizacao == "Bearer A3");
    rede.respostas = {{401, ""}, token("A4"), {401, ""}};
    conferir("spotify: 401 repetido nao entra em laco",
             s.consultar(3602 * 1000).tipo == Consulta::Falha && rede.respostas.empty());

    rede.respostas = {token("A5"), {429, "", 120}};
    c = s.consultar(3603 * 1000);
    conferir("spotify: 429 obedece", c.tipo == Consulta::Limite && c.esperaS == 120);
    rede.respostas = {{429, ""}};
    conferir("spotify: 429 sem prazo", s.consultar(3603 * 1000).esperaS == 30);
    rede.respostas = {{200, "{\"is_playing\":true,\"item\":null}"}};
    conferir("spotify: anuncio", s.consultar(3603 * 1000).tipo == Consulta::NadaTocando);
    rede.respostas = {{200, "{\"item\":{\"na"}};
    conferir("spotify: json cortado", s.consultar(3603 * 1000).tipo == Consulta::Falha);
    rede.respostas = {{200, R"({"is_playing":true,"item":{"id":null,"name":"X","artists":[{"name":"Y"}]}})"}};
    conferir("spotify: arquivo local", s.consultar(3603 * 1000).faixa.id == "X|Y");

    rede.respostas = {{0, ""}};
    conferir("spotify: rede fora na renovacao", s.consultar(9999999).tipo == Consulta::Falha);
    rede.respostas = {{400, R"({"error":"invalid_grant"})"}};
    conferir("spotify: login vencido", s.consultar(9999999).tipo == Consulta::PrecisaLogin);
    rede.pedidos.clear();
    conferir("spotify: nao insiste com token vencido",
             s.consultar(9999999).tipo == Consulta::PrecisaLogin && rede.pedidos.empty());
}

static void testarEntrar() {
    Rede rede;
    std::string guardado;
    Spotify s(rede.http(), "id", "", [&](const std::string& t) { guardado = t; });
    conferir("entrar: sem token pede login", s.consultar(0).tipo == Consulta::PrecisaLogin);
    rede.respostas = {{400, R"({"error":"invalid_grant"})"}};
    conferir("entrar: codigo recusado",
             s.entrar("c", "v", "https://x/", 0).tipo == Consulta::Falha && guardado.empty());
    rede.pedidos.clear();
    rede.respostas = {token("A", "R"), {204, ""}};
    conferir("entrar: guarda o token",
             s.entrar("c/1", "v", "https://x/", 0).tipo == Consulta::Ok && guardado == "R");
    conferir("entrar: pedido", rede.pedidos[0].formulario ==
                                   "grant_type=authorization_code&code=c%2F1&redirect_uri="
                                   "https%3A%2F%2Fx%2F&client_id=id&code_verifier=v");
    conferir("entrar: consulta em seguida, sem renovar",
             s.consultar(1).tipo == Consulta::NadaTocando && rede.pedidos.size() == 2);
}

// Bancada do controlador: relógio, Spotify e LRCLIB sob controle do teste.
struct Bancada {
    int64_t agora = 0;
    Consulta consulta;
    ResultadoBusca letra;
    int buscas = 0;
    int64_t demoraBusca = 0;
    std::vector<Estado> publicados;
    Controlador ctl{{[this](int64_t) { return consulta; },
                     [this](const Musica&) {
                         ++buscas;
                         agora += demoraBusca;
                         return letra;
                     },
                     [this] { return agora; },
                     [this](const Estado& e) { publicados.push_back(e); },
                     [this](const std::string&) { ++capas; return capa; }}};
    int capas = 0;
    std::shared_ptr<const Capa> capa;

    void tocar(const std::string& id, int64_t progresso, bool tocando = true) {
        consulta = {};
        consulta.tipo = Consulta::Ok;
        consulta.faixa.id = consulta.faixa.titulo = id;
        consulta.faixa.duracaoMs = 100000;
        consulta.faixa.progressoMs = progresso;
        consulta.faixa.tocando = tocando;
    }
    void responder(Consulta::Tipo tipo, int esperaS = 0) {
        consulta = {};
        consulta.tipo = tipo;
        consulta.esperaS = esperaS;
    }
    const Estado& ultimo() const { return publicados.back(); }
    std::string naTela() const { return montarQuadro(ultimo(), agora).atual; }
};

static void testarControlador() {
    Bancada b;
    b.letra = {ResultadoBusca::Achou, lerLrc("[00:10.00]dez\n[00:20.00]vinte")};
    b.demoraBusca = 4000;
    b.tocar("a", 9000);
    conferir("controle: apos a busca, consulta ja", b.ctl.passo() == 0);
    conferir("controle: publica Buscando antes", b.publicados[0].fase == Fase::Buscando);
    conferir("controle: tempo da busca e descontado",
             b.ultimo().fase == Fase::ComLetra && b.naTela() == "dez");
    b.tocar("a", 13000);
    conferir("controle: ritmo tocando", b.ctl.passo() == 3000 && b.buscas == 1);
    b.agora += 7500;
    conferir("controle: avanca entre consultas", b.naTela() == "vinte");

    b.tocar("a", 99000);
    conferir("controle: consulta logo apos o fim", b.ctl.passo() == 1300);
    b.tocar("a", 100000);
    conferir("controle: nao martela no fim", b.ctl.passo() == 500);

    b.tocar("b", 0);
    b.letra = {ResultadoBusca::NaoAchou, {}};
    b.ctl.passo();
    conferir("controle: musica nova troca a letra",
             b.ultimo().fase == Fase::SemLetra && !b.ultimo().letra && b.buscas == 2);

    b.tocar("b", 5000, false);
    conferir("controle: pausa curta", b.ctl.passo() == 3000);
    b.agora += 30000;
    conferir("controle: pausa congela a posicao", b.ultimo().posicaoMs(b.agora) == 5000);
    b.agora += 31000;
    conferir("controle: pausa longa", b.ctl.passo() == 10000);
    b.tocar("b", 5000);
    conferir("controle: retomada volta ao ritmo", b.ctl.passo() == 3000);

    b.responder(Consulta::Limite, 120);
    conferir("controle: 429 espera o pedido", b.ctl.passo() == 120000);
    conferir("controle: 429 mantem a musica", b.ultimo().fase == Fase::SemLetra);
    b.agora += 200000;
    b.ctl.passo();
    conferir("controle: 429 depois do fim vira aviso", b.ultimo().fase == Fase::ErroSpotify);

    b.responder(Consulta::Falha);
    const int64_t e1 = b.ctl.passo(), e2 = b.ctl.passo(), e3 = b.ctl.passo();
    conferir("controle: falhas espacam", e1 == 5000 && e2 == 10000 && e3 == 20000);
    for (int i = 0; i < 80; ++i) b.ctl.passo();
    conferir("controle: espera tem teto", b.ctl.passo() == 60000);

    b.responder(Consulta::NadaTocando);
    b.ctl.passo();
    conferir("controle: parado", b.ultimo().fase == Fase::Parado && b.naTela() == "Nada tocando");
    b.responder(Consulta::PrecisaLogin);
    b.ctl.passo();
    conferir("controle: login", b.ultimo().fase == Fase::Login);

    conferir("controle: login sem endereco nao mostra codigo",
             b.ctl.precisaLogin() && montarQuadro(b.ultimo(), 0).qr.empty());
    b.ctl.mostrarLogin("10.0.0.2", "aviso");
    conferir("controle: codigo do login",
             montarQuadro(b.ultimo(), 0).qr == "http://10.0.0.2/" &&
                 montarQuadro(b.ultimo(), 0).proxima == "aviso");

    // LRCLIB fora do ar: tenta de novo sem parar de acompanhar a música.
    b.demoraBusca = 0;
    b.buscas = 0;
    b.letra = {ResultadoBusca::Falha, {}};
    b.tocar("c", 0);
    b.ctl.passo();
    b.ctl.passo();
    conferir("controle: letra espera para tentar",
             b.ultimo().fase == Fase::ErroLetra && b.buscas == 1);
    b.agora += 10000;
    b.letra = {ResultadoBusca::Instrumental, {}};
    b.ctl.passo();
    conferir("controle: nova tentativa", b.ultimo().fase == Fase::Instrumental && b.buscas == 2);

    b.ctl.semWifi("motivo");
    conferir("controle: sem wifi mantem a musica", b.ultimo().fase == Fase::Instrumental);
    b.agora += 200000;
    b.ctl.semWifi("motivo");
    conferir("controle: sem wifi apos o fim",
             b.ultimo().fase == Fase::SemWifi && b.ultimo().detalhe == "motivo");
}

static void testarCapa() {
    Bancada b;
    const auto tocar = [&](const char* id, const char* url) {
        b.tocar(id, 0);
        b.consulta.faixa.capaUrl = url;
        return b.ctl.passo();
    };
    tocar("a", "u1");
    conferir("capa: a letra vem antes", b.buscas == 1 && b.capas == 0);
    conferir("capa: falha nao insiste sem parar",
             tocar("a", "u1") == 3000 && tocar("a", "u1") && tocar("a", "u1") &&
                 tocar("a", "u1") && b.capas == 3);
    b.capa = std::make_shared<const Capa>(Capa{0x123456, {}});
    tocar("b", "u1");
    tocar("b", "u1");
    conferir("capa: chega e muda o fundo", b.capas == 4 && montarQuadro(b.ultimo(), 0).cor == 0x123456);
    tocar("c", "u1");
    tocar("c", "u1");
    conferir("capa: mesmo album reaproveita", b.capas == 4 && b.ultimo().capa);
    tocar("d", "u2");
    conferir("capa: outro album limpa a antiga", !b.ultimo().capa);

    // Cores: a dominante, escura o bastante para o texto branco.
    const auto pintar = [](std::initializer_list<std::array<int, 4>> partes) {
        std::vector<uint8_t> rgb;
        for (const auto& p : partes)
            for (int i = 0; i < p[0]; ++i)
                for (int k = 1; k < 4; ++k) rgb.push_back(static_cast<uint8_t>(p[k]));
        return corDoFundo(rgb.data(), rgb.size() / 3);
    };
    const auto r = [](uint32_t c) { return int(c >> 16); };
    const auto g = [](uint32_t c) { return int(c >> 8 & 255); };
    const auto a = [](uint32_t c) { return int(c & 255); };
    const uint32_t azul = pintar({{70, 40, 120, 220}, {20, 250, 200, 40}, {10, 0, 0, 0}});
    conferir("cor: dominante", a(azul) > g(azul) && g(azul) > r(azul));
    bool legivel = true;
    for (uint32_t c : {azul, pintar({{9, 255, 255, 0}}), pintar({{9, 0, 255, 255}}),
                       pintar({{9, 255, 255, 255}}), pintar({{9, 255, 0, 0}})}) {
        legivel &= contrasteComBranco(c) >= 6.0f;
    }
    conferir("cor: branco sempre legivel", legivel);
    const uint32_t cinza = pintar({{90, 200, 200, 200}, {10, 30, 30, 30}});
    conferir("cor: capa em preto e branco fica neutra", r(cinza) == g(cinza) && g(cinza) == a(cinza));
    conferir("cor: capa preta", contrasteComBranco(pintar({{9, 0, 0, 0}})) > 6);
    conferir("cor: sem pixels", corDoFundo(nullptr, 0) == COR_PADRAO);

    const uint8_t quatro[] = {0, 0, 0, 255, 255, 255, 255, 255, 255, 0, 0, 0};
    const auto um = reduzirImagem(quatro, 2, 2, 1);
    conferir("capa: reduz pela media", um.size() == 1 && (um[0] >> 11) == 16);
}

static void testarTelas() {
    Estado e;
    e.faixa.titulo = "T";
    e.faixa.artistas = "A, B";
    e.faixa.tocando = true;
    e.faixa.duracaoMs = 100000;
    e.lidoEmMs = 5000;
    e.fase = Fase::Buscando;
    const Quadro buscando = montarQuadro(e, 5000);
    e.fase = Fase::SemLetra;
    conferir("tela: fim da busca muda a tela", montarQuadro(e, 5000) != buscando);

    e.fase = Fase::ComLetra;
    e.letra = std::make_shared<const Letra>(lerLrc("[00:01.00]um\n[00:02.00]\n[00:03.00]tres"));
    Quadro q = montarQuadro(e, 5500);
    conferir("tela: antes do primeiro verso",
             q.atual.empty() && q.proxima == "um" && q.artista == "A, B");
    conferir("tela: ajuste adianta", montarQuadro(e, 5500, 600).atual == "um");
    q = montarQuadro(e, 7000);
    conferir("tela: silencio", q.anterior == "um" && q.atual.empty() && q.proxima == "tres");
    conferir("tela: mesma linha nao redesenha", montarQuadro(e, 7100) == q);
    Quadro depois = montarQuadro(e, 8100);
    conferir("tela: verso seguinte desliza", q.avancaPara(depois) && !depois.avancaPara(q) && !q.avancaPara(q));
    depois = q;
    depois.posicaoS += 1;
    conferir("tela: segundo muda so o rodape", depois != q && depois.mesmoSemRodape(q));
    e.faixa.tocando = false;
    conferir("tela: pausa redesenha", montarQuadro(e, 5000) != q && montarQuadro(e, 5000).pausado);

    std::string texto;
    for (int i = 0; i < 20; ++i) texto += "l" + std::to_string(i) + "\n";
    e.letra = std::make_shared<const Letra>(lerTextoSimples(texto, 100000));
    const auto em = [&](int64_t ms) {
        e.faixa.progressoMs = ms;
        return montarQuadro(e, 0);
    };
    conferir("tela: texto comeca no topo", em(0).estilo == Quadro::Texto &&
                                               em(0).linhas.size() == 7 && em(0).linhas[0] == "l0");
    conferir("tela: texto rola", em(50000).linhas[3] == "l10");
    conferir("tela: texto para no fim", em(99999).linhas.size() == 7 && em(99999).linhas[6] == "l19");
}

int main() {
    testarSpotify();
    testarEntrar();
    testarControlador();
    testarCapa();
    testarTelas();
    return resumo();
}
