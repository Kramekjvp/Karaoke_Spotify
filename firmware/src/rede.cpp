#include "rede.hpp"

#include <esp_crt_bundle.h>
#include <esp_event.h>
#include <esp_http_client.h>
#include <esp_log.h>
#include <esp_netif.h>
#include <esp_wifi.h>
#include <strings.h>

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <cstring>

namespace {

esp_netif_t* interface = nullptr;

const char* TAG = "rede";
constexpr size_t MAXIMO_RESPOSTA = 512 * 1024;

std::atomic<bool> querConectar{false};
std::atomic<bool> temIp{false};
std::atomic<int> ultimoMotivo{0};

void aoEvento(void*, esp_event_base_t base, int32_t id, void* dados) {
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        if (querConectar) esp_wifi_connect();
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

bool rede::iniciar() {
    if (esp_netif_init() != ESP_OK) return false;
    const esp_err_t laco = esp_event_loop_create_default();
    if (laco != ESP_OK && laco != ESP_ERR_INVALID_STATE) return false;  // já existia
    interface = esp_netif_create_default_wifi_sta();
    if (!interface) return false;

    wifi_init_config_t inicial = WIFI_INIT_CONFIG_DEFAULT();
    if (esp_wifi_init(&inicial) != ESP_OK) return false;
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, aoEvento, nullptr);
    esp_event_handler_register(IP_EVENT, ESP_EVENT_ANY_ID, aoEvento, nullptr);
    return esp_wifi_set_storage(WIFI_STORAGE_RAM) == ESP_OK;
}

bool rede::conectar(const std::string& nome, const std::string& senha) {
    wifi_config_t cfg = {};
    if (nome.size() > sizeof(cfg.sta.ssid) || senha.size() > sizeof(cfg.sta.password)) {
        return false;
    }
    std::memcpy(cfg.sta.ssid, nome.data(), nome.size());
    std::memcpy(cfg.sta.password, senha.data(), senha.size());
    querConectar = true;
    return esp_wifi_set_mode(WIFI_MODE_STA) == ESP_OK &&
           esp_wifi_set_config(WIFI_IF_STA, &cfg) == ESP_OK && esp_wifi_start() == ESP_OK;
}

std::vector<std::string> rede::procurar() {
    std::vector<std::string> nomes;
    if (esp_wifi_set_mode(WIFI_MODE_STA) != ESP_OK || esp_wifi_start() != ESP_OK) return nomes;
    uint16_t total = 0;
    if (esp_wifi_scan_start(nullptr, true) == ESP_OK) esp_wifi_scan_get_ap_num(&total);
    std::vector<wifi_ap_record_t> achadas(std::min<uint16_t>(total, 30));
    total = achadas.size();
    // Já vêm ordenadas pela força do sinal.
    if (total > 0 && esp_wifi_scan_get_ap_records(&total, achadas.data()) == ESP_OK) {
        for (uint16_t i = 0; i < total; ++i) {
            const std::string nome = reinterpret_cast<const char*>(achadas[i].ssid);
            const bool repetida = std::find(nomes.begin(), nomes.end(), nome) != nomes.end();
            if (!nome.empty() && !repetida) nomes.push_back(nome);
        }
    }
    return nomes;
}

bool rede::abrirPonto(const std::string& nome, const std::string& senha) {
    wifi_config_t cfg = {};
    if (nome.size() > sizeof(cfg.ap.ssid) || senha.size() >= sizeof(cfg.ap.password)) return false;
    std::memcpy(cfg.ap.ssid, nome.data(), nome.size());
    std::memcpy(cfg.ap.password, senha.data(), senha.size());
    cfg.ap.ssid_len = nome.size();
    cfg.ap.channel = 1;
    cfg.ap.authmode = WIFI_AUTH_WPA2_PSK;
    cfg.ap.max_connection = 2;

    esp_netif_t* ponto = esp_netif_create_default_wifi_ap();
    if (!ponto) return false;
    // Faz os celulares usarem o DNS do aparelho, que leva ao portal.
    esp_netif_dns_info_t dns = {};
    dns.ip.type = ESP_IPADDR_TYPE_V4;
    dns.ip.u_addr.ip4.addr = ESP_IP4TOADDR(IP_PONTO[0], IP_PONTO[1], IP_PONTO[2], IP_PONTO[3]);
    uint8_t oferecer = 2;  // OFFER_DNS
    esp_netif_dhcps_stop(ponto);
    const bool dnsOk =
        esp_netif_dhcps_option(ponto, ESP_NETIF_OP_SET, ESP_NETIF_DOMAIN_NAME_SERVER, &oferecer,
                               sizeof(oferecer)) == ESP_OK &&
        esp_netif_set_dns_info(ponto, ESP_NETIF_DNS_MAIN, &dns) == ESP_OK;
    if (!dnsOk) ESP_LOGW(TAG, "DNS do portal nao configurado; abra 192.168.4.1");

    esp_wifi_stop();
    return esp_wifi_set_mode(WIFI_MODE_AP) == ESP_OK &&
           esp_wifi_set_config(WIFI_IF_AP, &cfg) == ESP_OK && esp_wifi_start() == ESP_OK;
}

int rede::aparelhosNoPonto() {
    wifi_sta_list_t lista = {};
    return esp_wifi_ap_get_sta_list(&lista) == ESP_OK ? lista.num : 0;
}

std::string rede::ip() {
    esp_netif_ip_info_t info = {};
    if (!temIp || esp_netif_get_ip_info(interface, &info) != ESP_OK) return "";
    char texto[16];
    return esp_ip4addr_ntoa(&info.ip, texto, sizeof(texto)) ? texto : "";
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
        cfg.user_agent = "LetrasESP32/0.4";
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
