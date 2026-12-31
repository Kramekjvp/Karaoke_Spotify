#include "cofre.hpp"

#include <esp_log.h>
#include <nvs.h>
#include <nvs_flash.h>

namespace {

const char* TAG = "cofre";
constexpr const char* ESPACO = "letras";
constexpr const char* REDE = "rede";
constexpr const char* SENHA = "senha";
constexpr const char* CLIENTE = "cliente";
constexpr const char* TOKEN = "token";
constexpr const char* PORTAL = "portal";

// Abre a NVS e a fecha ao sair do escopo.
class Gaveta {
public:
    Gaveta() : _aberta(nvs_open(ESPACO, NVS_READWRITE, &_nvs) == ESP_OK) {}
    ~Gaveta() {
        if (_aberta) nvs_close(_nvs);
    }
    Gaveta(const Gaveta&) = delete;
    Gaveta& operator=(const Gaveta&) = delete;

    bool tem(const char* chave) const {
        size_t tamanho = 0;
        return _aberta && nvs_get_str(_nvs, chave, nullptr, &tamanho) == ESP_OK;
    }
    std::string ler(const char* chave) const {
        size_t tamanho = 0;  // inclui o terminador
        if (!_aberta || nvs_get_str(_nvs, chave, nullptr, &tamanho) != ESP_OK || tamanho == 0) {
            return "";
        }
        std::string s(tamanho, '\0');
        if (nvs_get_str(_nvs, chave, &s[0], &tamanho) != ESP_OK) return "";
        s.resize(tamanho - 1);
        return s;
    }
    void gravar(const char* chave, const std::string& valor) {
        _ok = _ok && _aberta && nvs_set_str(_nvs, chave, valor.c_str()) == ESP_OK;
    }
    void apagar(const char* chave) {
        if (tem(chave)) _ok = _ok && nvs_erase_key(_nvs, chave) == ESP_OK;
    }
    bool concluir() {
        _ok = _ok && _aberta && nvs_commit(_nvs) == ESP_OK;
        if (!_ok) ESP_LOGE(TAG, "Falha ao gravar");
        return _ok;
    }

private:
    nvs_handle_t _nvs = 0;
    bool _aberta;
    bool _ok = true;
};

}  // namespace

bool cofre::iniciar() {
    esp_err_t erro = nvs_flash_init();
    if (erro == ESP_ERR_NVS_NO_FREE_PAGES || erro == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        erro = nvs_flash_init();
    }
    return erro == ESP_OK;
}

Ajustes cofre::lerAjustes() {
    const Gaveta g;
    return {g.ler(REDE), g.ler(SENHA), g.ler(CLIENTE)};
}

bool cofre::guardarAjustes(const Ajustes& a) {
    Gaveta g;
    if (g.ler(CLIENTE) != a.clientId) g.apagar(TOKEN);
    g.gravar(CLIENTE, a.clientId);
    g.gravar(SENHA, a.senha);
    g.gravar(REDE, a.rede);
    return g.concluir();
}

std::string cofre::lerToken() { return Gaveta().ler(TOKEN); }

void cofre::guardarToken(const std::string& token) {
    Gaveta g;
    g.gravar(TOKEN, token);
    g.concluir();
}

void cofre::pedirPortal(const std::string& aviso) {
    Gaveta g;
    g.gravar(PORTAL, aviso);
    g.concluir();
}

cofre::PedidoPortal cofre::retirarPedidoPortal() {
    Gaveta g;
    if (!g.tem(PORTAL)) return {};
    const PedidoPortal p{true, g.ler(PORTAL)};
    g.apagar(PORTAL);
    g.concluir();
    return p;
}
