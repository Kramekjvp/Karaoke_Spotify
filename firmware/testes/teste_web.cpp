// Testes do servidor local: formulários, DNS do portal, portal e login.
#include "../src/login.hpp"
#include "../src/portal.hpp"
#include "conferir.hpp"

static bool contem(const std::string& s, const std::string& t) {
    return s.find(t) != std::string::npos;
}

static void testarPecas() {
    auto f = lerFormulario("a=1&b=dois+tr%C3%AAs&c=&d&e=x%3Dy%26z&g=100%");
    conferir("form: campos", f["a"] == "1" && f["b"] == "dois três" && f["c"].empty() &&
                                 f["e"] == "x=y&z" && f["g"] == "100%");
    conferir("html: escapa", escaparHtml("<a b='\"&") == "&lt;a b=&#39;&quot;&amp;");

    const uint8_t ip[4] = {192, 168, 4, 1};
    std::string q("\x12\x34\x01\x00\x00\x01\x00\x00\x00\x00\x00\x00\x01" "a\x02" "br\x00\x00\x01\x00\x01", 22);
    const std::string r = responderDns(q, ip);
    conferir("dns: aponta para o aparelho",
             r.size() == q.size() + 16 && r.substr(0, 2) == "\x12\x34" && (r[2] & 0x80) &&
                 r[7] == 1 && r.substr(r.size() - 4) == std::string("\xC0\xA8\x04\x01", 4));
    std::string v6 = q;
    v6[19] = 28;
    conferir("dns: ipv6 sem resposta", responderDns(v6, ip).size() == q.size());
    bool cortado = true;
    for (size_t n = 0; n < q.size(); ++n) cortado &= responderDns(q.substr(0, n), ip).empty();
    conferir("dns: pedido cortado", cortado);
    std::string resposta = q;
    resposta[2] = '\x81';
    conferir("dns: ignora respostas", responderDns(resposta, ip).empty());
}

static const std::string ID(32, 'a');

static void testarPortal() {
    Ajustes gravado;
    int gravacoes = 0;
    bool funciona = true;
    Portal p({"Casa", "senha-velha", ID}, {"Casa", "<b>Vizinho"}, "Confira a senha",
             [&](const Ajustes& a) { gravado = a; ++gravacoes; return funciona; });
    const std::string html = p.atender({false, "/", ""}).corpo;
    conferir("portal: formulario", contem(html, "Confira a senha") && contem(html, ID) &&
                                       contem(html, "value=\"Casa\" selected"));
    conferir("portal: escapa nome de rede",
             contem(html, "&lt;b&gt;Vizinho") && !contem(html, "<b>Vizinho"));
    conferir("portal: nao revela a senha", !contem(html, "senha-velha"));
    const RespostaWeb teste = p.atender({false, "/generate_204", ""});
    conferir("portal: celular e levado a pagina",
             teste.status == 302 && teste.destino == "http://192.168.4.1/");

    const auto salvar = [&](const std::string& corpo) {
        return p.atender({true, "/salvar", corpo}).corpo;
    };
    conferir("portal: exige rede", contem(salvar("rede=&outra=&client=" + ID), "Escolha a rede"));
    conferir("portal: senha curta", contem(salvar("rede=X&senha=123&client=" + ID), "8 a 64"));
    conferir("portal: client id invalido",
             contem(salvar("rede=X&senha=12345678&client=%3Cx"), "32 letras") && gravacoes == 0);
    funciona = false;
    conferir("portal: falha ao gravar",
             contem(salvar("rede=Casa&client=" + ID), "gravar") && !p.concluido());
    funciona = true;
    salvar("rede=Casa&outra=&senha=&client=+" + ID + "+");
    conferir("portal: mantem a senha da mesma rede",
             p.concluido() && gravado.senha == "senha-velha" && gravado.clientId == ID);
    salvar("rede=Casa&outra=Nova+rede&senha=&client=" + ID);
    conferir("portal: rede digitada, aberta", gravado.rede == "Nova rede" && gravado.senha.empty());
}

static void testarLogin() {
    // Vetor do apêndice B da RFC 7636.
    uint8_t semente = 0;
    std::string resumido;
    Login login(ID, "https://pagina/x/",
                {[&](uint8_t* d, size_t n) { while (n--) *d++ = semente++; },
                 [&](const std::string& s) {
                     resumido = s;
                     return Login::Sha256{19,  211, 30, 150, 26,  26, 216, 236, 47,  22, 177,
                                          12,  76,  152, 46, 8,   118, 168, 120, 173, 109, 241,
                                          68,  86,  110, 225, 137, 74, 203, 112, 249, 195};
                 }});
    login.definirIp("192.168.0.10");
    const RespostaWeb ida = login.atender({false, "/", ""});
    conferir("login: endereco do spotify",
             ida.status == 302 && ida.destino.rfind("https://accounts.spotify.com/authorize?", 0) == 0 &&
                 contem(ida.destino, "client_id=" + ID) &&
                 contem(ida.destino, "redirect_uri=https%3A%2F%2Fpagina%2Fx%2F&") &&
                 contem(ida.destino, "state=192.168.0.10~AAECAwQFBgcICQoLDA0ODw&"));
    conferir("login: desafio PKCE da RFC",
             contem(ida.destino, "code_challenge=E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM"));
    conferir("login: verificador fica no aparelho",
             resumido.size() == 64 && !contem(ida.destino, resumido));
    conferir("login: abrir duas vezes nao muda", login.atender({false, "/", ""}).destino == ida.destino);

    const std::string state = "state=192.168.0.10~AAECAwQFBgcICQoLDA0ODw";
    Login::Retorno r;
    conferir("login: state errado", login.atender({true, "/codigo", "code=c&state=x"}).status == 400 &&
                                        login.atender({true, "/codigo", ""}).status == 400 &&
                                        !login.retirar(r));
    conferir("login: codigo aceito", login.atender({true, "/codigo", "code=c%2F1&" + state}).status == 200 &&
                                         login.retirar(r) && r.codigo == "c/1" &&
                                         r.verificador == resumido && !login.retirar(r));
    conferir("login: state vale uma vez",
             login.atender({true, "/codigo", "code=c&" + state}).status == 400);

    const std::string outra = login.atender({false, "/", ""}).destino;
    conferir("login: novo state na nova tentativa", outra != ida.destino);
    const size_t i = outra.find("state=");
    login.atender({true, "/codigo", "error=access_denied&" + outra.substr(i, outra.find('&', i) - i)});
    conferir("login: recusado", login.retirar(r) && r.codigo.empty());

    login.atender({false, "/", ""});
    login.definirIp("10.0.0.5");
    conferir("login: troca de ip recomeca",
             contem(login.atender({false, "/", ""}).destino, "state=10.0.0.5~"));
    conferir("login: outros enderecos", login.atender({false, "/x", ""}).status == 404 &&
                                            login.atender({true, "/", ""}).status == 404);
}

int main() {
    testarPecas();
    testarPortal();
    testarLogin();
    return resumo();
}
