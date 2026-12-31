#include "rede.hpp"

#include <esp_crt_bundle.h>
#include <esp_event.h>
#include <esp_http_client.h>
#include <esp_log.h>
#include <esp_netif.h>
#include <esp_wifi.h>
#include <nvs_flash.h>
#include <strings.h>

#include <atomic>
#include <cstdlib>
#include <cstring>

namespace {

const char* TAG = "rede";
constexpr size_t MAXIMO_RESPOSTA = 512 * 1024;

std::atomic<bool> temIp{false};
std::atomic<int> ultimoMotivo{0};

void aoEvento(void*, esp_event_base_t base, int32_t id, void* dados) {
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        ultimoMotivo = static_cast<wifi_event_sta_disconnected_t*>(dados)->reason;
        temIp = false;
        ESP_LOGW(TAG, "Wi-Fi desconectado, motivo %d", ultimoMotivo.load());
    } else if (base == IP_EVENT && id == IP_EVENT_STA_LOST_IP) {
        temIp = false;
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ultimoMotivo = 0;
        temIp = true;
        ESP_LOGI(TAG, "Wi-Fi conectado");
    }
}

esp_err_t aoReceber(esp_http_client_event_t* e) {
    auto* r = static_cast<rede::Recebido*>(e->user_data);
    if (e->event_id == HTTP_EVENT_ON_HEADER && strcasecmp(e->header_key, "Retry-After") == 0) {
        r->esperaS = std::atoi(e->header_value);
    }
    if (e->event_id != HTTP_EVENT_ON_DATA) return ESP_OK;
    if (r->corpo.size() + e->data_len > MAXIMO_RESPOSTA) {
        r->grandeDemais = true;
    } else {
        r->corpo.append(static_cast<const char*>(e->data), e->data_len);
    }
    return ESP_OK;
}

}  // namespace

bool rede::iniciar(const char* nome, const char* senha) {
    esp_err_t nvs = nvs_flash_init();
    if (nvs == ESP_ERR_NVS_NO_FREE_PAGES || nvs == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs = nvs_flash_init();
    }
    if (nvs != ESP_OK || esp_netif_init() != ESP_OK) return false;
    const esp_err_t laco = esp_event_loop_create_default();
    if (laco != ESP_OK && laco != ESP_ERR_INVALID_STATE) return false;  // já existia
    if (!esp_netif_create_default_wifi_sta()) return false;

    wifi_init_config_t inicial = WIFI_INIT_CONFIG_DEFAULT();
    if (esp_wifi_init(&inicial) != ESP_OK) return false;
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, aoEvento, nullptr);
    esp_event_handler_register(IP_EVENT, ESP_EVENT_ANY_ID, aoEvento, nullptr);

    wifi_config_t cfg = {};
    if (std::strlen(nome) > sizeof(cfg.sta.ssid) || std::strlen(senha) > sizeof(cfg.sta.password)) {
        return false;
    }
    std::memcpy(cfg.sta.ssid, nome, std::strlen(nome));
    std::memcpy(cfg.sta.password, senha, std::strlen(senha));
    return esp_wifi_set_storage(WIFI_STORAGE_RAM) == ESP_OK &&
           esp_wifi_set_mode(WIFI_MODE_STA) == ESP_OK &&
           esp_wifi_set_config(WIFI_IF_STA, &cfg) == ESP_OK && esp_wifi_start() == ESP_OK;
}

bool rede::conectado() { return temIp; }

void rede::reconectar() { esp_wifi_connect(); }

std::string rede::motivo() {
    switch (ultimoMotivo) {
        case 0: return "";
        case WIFI_REASON_NO_AP_FOUND: return "Rede não encontrada (só 2,4 GHz)";
        case WIFI_REASON_AUTH_FAIL:
        case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
        case WIFI_REASON_HANDSHAKE_TIMEOUT: return "Confira a senha do Wi-Fi";
        default: return "Tentando de novo...";
    }
}

rede::Conexao::~Conexao() { fechar(); }

void rede::Conexao::fechar() {
    if (_cliente) esp_http_client_cleanup(static_cast<esp_http_client_handle_t>(_cliente));
    _cliente = nullptr;
}

RespostaHttp rede::Conexao::pedir(const PedidoHttp& pedido) {
    const bool reaproveitada = _cliente != nullptr;
    RespostaHttp r = tentar(pedido);
    // O servidor pode ter encerrado a ligação parada: refaz uma vez, do zero.
    if (r.status == 0 && reaproveitada) r = tentar(pedido);
    return r;
}

RespostaHttp rede::Conexao::tentar(const PedidoHttp& pedido) {
    auto cliente = static_cast<esp_http_client_handle_t>(_cliente);
    if (cliente) {
        if (esp_http_client_set_url(cliente, pedido.url.c_str()) != ESP_OK) {
            fechar();
            return {};
        }
    } else {
        esp_http_client_config_t cfg = {};
        cfg.url = pedido.url.c_str();
        cfg.user_agent = "LetrasESP32/0.3";
        cfg.timeout_ms = 10000;
        cfg.buffer_size = 2048;
        cfg.buffer_size_tx = 2048;  // cabem o token e endereços longos
        cfg.crt_bundle_attach = esp_crt_bundle_attach;
        cfg.event_handler = aoReceber;
        cfg.user_data = &_recebido;
        cfg.keep_alive_enable = true;
        cliente = esp_http_client_init(&cfg);
        if (!cliente) return {};
        _cliente = cliente;
    }

    _recebido = {};
    if (pedido.autorizacao.empty()) {
        esp_http_client_delete_header(cliente, "Authorization");
    } else {
        esp_http_client_set_header(cliente, "Authorization", pedido.autorizacao.c_str());
    }
    const bool post = !pedido.formulario.empty();
    esp_http_client_set_method(cliente, post ? HTTP_METHOD_POST : HTTP_METHOD_GET);
    if (post) {
        esp_http_client_set_header(cliente, "Content-Type", "application/x-www-form-urlencoded");
    }
    esp_http_client_set_post_field(cliente, post ? pedido.formulario.c_str() : nullptr,
                                   static_cast<int>(pedido.formulario.size()));

    const esp_err_t erro = esp_http_client_perform(cliente);
    int status = esp_http_client_get_status_code(cliente);
    // Não registra endereço nem corpo: podem conter o token.
    ESP_LOGD(TAG, "HTTP: %s, status %d, %u bytes", esp_err_to_name(erro), status,
             static_cast<unsigned>(_recebido.corpo.size()));
    if (erro != ESP_OK) {
        // Num 401, a biblioteca devolve erro por não conhecer o tipo "Bearer",
        // mas o status é válido e indica que o token venceu.
        if (status != 401) status = 0;
        fechar();
    }
    if (_recebido.grandeDemais) status = 0;
    if (status <= 0) return {};
    return {status, std::move(_recebido.corpo), _recebido.esperaS};
}
