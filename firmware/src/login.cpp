#include "login.hpp"

#include <vector>

#include "http.hpp"

namespace {

std::string base64Url(const uint8_t* dados, size_t n) {
    static const char LETRAS[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    std::string s;
    uint32_t acumulado = 0;
    int bits = 0;
    for (size_t i = 0; i < n; ++i) {
        acumulado = (acumulado << 8) | dados[i];
        for (bits += 8; bits >= 6; bits -= 6) s += LETRAS[(acumulado >> (bits - 6)) & 63];
    }
    if (bits > 0) s += LETRAS[(acumulado << (6 - bits)) & 63];
    return s;
}

// Lê o fragmento, que o navegador não envia sozinho, e o entrega no corpo.
constexpr const char* PAGINA_CALLBACK =
    "<p id=\"m\">Entrando...</p><script>"
    "const m=document.getElementById('m'),d=location.hash.slice(1);"
    "history.replaceState(null,'','/callback');"
    "fetch('/codigo',{method:'POST',body:d}).then(r=>r.text()).then(t=>m.textContent=t)"
    ".catch(()=>m.textContent='Sem resposta do aparelho. Leia o QR code de novo.');"
    "</script>";

}  // namespace

Login::Login(std::string clientId, std::string pagina, Dependencias d)
    : _clientId(std::move(clientId)), _pagina(std::move(pagina)), _d(std::move(d)) {}

std::string Login::sortearTexto(size_t bytes) const {
    std::vector<uint8_t> dados(bytes);
    _d.sortear(dados.data(), dados.size());
    return base64Url(dados.data(), dados.size());
}

void Login::definirIp(const std::string& ip) {
    std::lock_guard<std::mutex> l(_trava);
    if (ip == _ip) return;
    _ip = ip;
    _state.clear();
}

bool Login::retirar(Retorno& r) {
    std::lock_guard<std::mutex> l(_trava);
    if (!_temRetorno) return false;
    r = std::move(_retorno);
    _retorno = {};
    _temRetorno = false;
    return true;
}

RespostaWeb Login::atender(const PedidoWeb& p) {
    std::lock_guard<std::mutex> l(_trava);
    if (p.post) return p.caminho == "/codigo" ? receber(p.corpo) : RespostaWeb{404, "", ""};
    if (p.caminho == "/") return iniciar();
    if (p.caminho == "/callback") return {200, montarPagina(PAGINA_CALLBACK), ""};
    return {404, "", ""};
}

RespostaWeb Login::iniciar() {
    // Reaproveita o par em andamento: a câmera do celular pode abrir o endereço
    // duas vezes, e um segundo sorteio invalidaria o primeiro.
    if (_state.empty()) {
        _state = _ip + "~" + sortearTexto(16);
        _verificador = sortearTexto(48);
    }
    const Sha256 resumo = _d.sha256(_verificador);
    return {302, "",
            "https://accounts.spotify.com/authorize?response_type=code&client_id=" +
                codificarUrl(_clientId) +
                "&scope=user-read-currently-playing&redirect_uri=" + codificarUrl(_pagina) +
                "&state=" + codificarUrl(_state) + "&code_challenge_method=S256&code_challenge=" +
                base64Url(resumo.data(), resumo.size())};
}

RespostaWeb Login::receber(const std::string& corpo) {
    auto campos = lerFormulario(corpo);
    if (_state.empty() || campos["state"] != _state) {
        return {400, "Este login venceu. Leia o QR code de novo.", ""};
    }
    _retorno = {campos["code"], _verificador};
    _temRetorno = true;
    _state.clear();  // vale uma vez só
    _verificador.clear();
    if (_retorno.codigo.empty()) {
        return {200, "O acesso não foi autorizado. Leia o QR code para tentar de novo.", ""};
    }
    return {200, "Recebido! Veja a tela do aparelho.", ""};
}
