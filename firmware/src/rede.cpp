#include "rede.hpp"

#include <esp_crt_bundle.h>
#include <esp_event.h>
#include <esp_http_client.h>
#include <esp_log.h>
#include <esp_netif.h>
#include <esp_wifi.h>
#include <nvs_flash.h>

#include <atomic>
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

struct Recebido {
    std::string corpo;
    bool grandeDemais = false;
};

esp_err_t aoReceber(esp_http_client_event_t* e) {
    if (e->event_id != HTTP_EVENT_ON_DATA) return ESP_OK;
    auto* r = static_cast<Recebido*>(e->user_data);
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

RespostaHttp rede::get(const std::string& url) {
    Recebido recebido;
    esp_http_client_config_t cfg = {};
    cfg.url = url.c_str();
    cfg.user_agent = "LetrasESP32/0.2";
    cfg.timeout_ms = 15000;
    cfg.buffer_size_tx = 1024;  // títulos com acentos geram endereços longos
    cfg.crt_bundle_attach = esp_crt_bundle_attach;
    cfg.event_handler = aoReceber;
    cfg.user_data = &recebido;
    esp_http_client_handle_t cliente = esp_http_client_init(&cfg);
    if (!cliente) return {};
    const esp_err_t erro = esp_http_client_perform(cliente);
    const int status = erro == ESP_OK ? esp_http_client_get_status_code(cliente) : 0;
    esp_http_client_cleanup(cliente);
    ESP_LOGI(TAG, "GET: %s, status %d, %u bytes", esp_err_to_name(erro), status,
             static_cast<unsigned>(recebido.corpo.size()));
    if (recebido.grandeDemais) return {};
    return {status, std::move(recebido.corpo)};
}
