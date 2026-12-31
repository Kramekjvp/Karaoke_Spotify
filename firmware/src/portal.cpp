#include "portal.hpp"

#include <algorithm>
#include <cctype>

namespace {

constexpr const char* ENDERECO = "http://192.168.4.1/";

std::string semEspacos(const std::string& s) {
    const size_t a = s.find_first_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}

// Devolve o problema encontrado, ou vazio.
std::string conferirAjustes(const Ajustes& a) {
    if (a.rede.empty()) return "Escolha a rede Wi-Fi.";
    if (a.rede.size() > 32) return "O nome da rede é longo demais.";
    if (!a.senha.empty() && (a.senha.size() < 8 || a.senha.size() > 64)) {
        return "A senha do Wi-Fi tem de 8 a 64 caracteres.";
    }
    const bool valido = a.clientId.size() == 32 &&
                        std::all_of(a.clientId.begin(), a.clientId.end(), [](unsigned char c) {
                            return c < 0x80 && std::isalnum(c);
                        });
    return valido ? "" : "O Client ID tem 32 letras e números.";
}

}  // namespace

Portal::Portal(Ajustes atuais, std::vector<std::string> redes, std::string aviso,
               std::function<bool(const Ajustes&)> guardar)
    : _atuais(std::move(atuais)),
      _redes(std::move(redes)),
      _aviso(std::move(aviso)),
      _guardar(std::move(guardar)) {}

RespostaWeb Portal::atender(const PedidoWeb& p) {
    if (p.post) return p.caminho == "/salvar" ? salvar(p.corpo) : RespostaWeb{404, "", ""};
    if (p.caminho == "/") return formulario(_aviso, _atuais);
    // Qualquer outro endereço é o celular testando a internet: leva ao portal.
    return {302, "", ENDERECO};
}

RespostaWeb Portal::formulario(const std::string& aviso, const Ajustes& a) const {
    const bool naLista = std::find(_redes.begin(), _redes.end(), a.rede) != _redes.end();
    std::string opcoes;
    for (const auto& r : _redes) {
        const std::string nome = escaparHtml(r);
        opcoes += "<option value=\"" + nome + "\"" + (r == a.rede ? " selected" : "") + ">" +
                  nome + "</option>";
    }
    opcoes += std::string("<option value=\"\"") + (naLista || _redes.empty() ? "" : " selected") +
              ">Outra (digite abaixo)</option>";

    std::string html;
    if (!aviso.empty()) html += "<p class=\"aviso\">" + escaparHtml(aviso) + "</p>";
    html += "<form method=\"post\" action=\"/salvar\">"
            "<label>Rede Wi-Fi<select name=\"rede\">" + opcoes + "</select></label>"
            "<label>Outra rede<input name=\"outra\" maxlength=\"32\" autocapitalize=\"none\" "
            "autocorrect=\"off\" value=\"" + (naLista ? "" : escaparHtml(a.rede)) + "\"></label>"
            "<small>Precisa ser de 2,4 GHz.</small>"
            "<label>Senha do Wi-Fi<input name=\"senha\" type=\"password\" maxlength=\"64\"></label>";
    if (!_atuais.rede.empty()) html += "<small>Em branco, mantém a senha atual da rede salva.</small>";
    html += "<label>Client ID do Spotify<input name=\"client\" autocapitalize=\"none\" "
            "autocorrect=\"off\" value=\"" + escaparHtml(a.clientId) + "\"></label>"
            "<small>Do seu app em developer.spotify.com/dashboard.</small>"
            "<button>Salvar</button></form>";
    return {200, montarPagina(html), ""};
}

RespostaWeb Portal::salvar(const std::string& corpo) {
    auto campos = lerFormulario(corpo);
    Ajustes a;
    // Nomes de rede podem ter espaços nas pontas; não mexer no que veio da lista.
    a.rede = campos["outra"].empty() ? campos["rede"] : campos["outra"];
    a.senha = campos["senha"];
    a.clientId = semEspacos(campos["client"]);
    if (a.senha.empty() && a.rede == _atuais.rede) a.senha = _atuais.senha;

    const std::string problema = conferirAjustes(a);
    if (!problema.empty()) return formulario(problema, a);
    if (!_guardar(a)) return formulario("Não consegui gravar. Tente de novo.", a);
    _concluido = true;
    return {200,
            montarPagina("<p>Pronto! O aparelho vai reiniciar e entrar na rede.</p>"
                         "<p>Volte o celular para o seu Wi-Fi e siga a tela do aparelho.</p>"),
            ""};
}
