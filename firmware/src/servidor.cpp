#include "servidor.hpp"

#include <esp_http_server.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <lwip/sockets.h>

#include <cstring>

namespace {

const char* TAG = "servidor";
constexpr size_t MAXIMO_CORPO = 4096;

const char* textoStatus(int status) {
    switch (status) {
        case 200: return "200 OK";
        case 302: return "302 Found";
        case 400: return "400 Bad Request";
        case 404: return "404 Not Found";
        default: return "500 Internal Server Error";
    }
}

esp_err_t aoPedir(httpd_req_t* req) {
    PedidoWeb p;
    p.post = req->method == HTTP_POST;
    p.caminho = req->uri;
    p.caminho = p.caminho.substr(0, p.caminho.find('?'));
    if (req->content_len > MAXIMO_CORPO) return ESP_FAIL;  // encerra a ligação
    p.corpo.resize(req->content_len);
    for (size_t lido = 0; lido < p.corpo.size();) {
        const int n = httpd_req_recv(req, &p.corpo[lido], p.corpo.size() - lido);
        if (n <= 0) return ESP_FAIL;
        lido += n;
    }
    const RespostaWeb r = (*static_cast<const Atender*>(req->user_ctx))(p);
    httpd_resp_set_status(req, textoStatus(r.status));
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    if (!r.destino.empty()) httpd_resp_set_hdr(req, "Location", r.destino.c_str());
    return httpd_resp_send(req, r.corpo.c_str(), r.corpo.size());
}

uint8_t ipDns[4];

void tarefaDns(void* parametro) {
    const int s = static_cast<int>(reinterpret_cast<intptr_t>(parametro));
    char buffer[512];
    for (;;) {
        sockaddr_in de = {};
        socklen_t tamanho = sizeof(de);
        const int n = recvfrom(s, buffer, sizeof(buffer), 0, reinterpret_cast<sockaddr*>(&de),
                               &tamanho);
        if (n <= 0) {
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }
        const std::string r = responderDns(std::string(buffer, n), ipDns);
        if (!r.empty()) {
            sendto(s, r.data(), r.size(), 0, reinterpret_cast<sockaddr*>(&de), tamanho);
        }
    }
}

}  // namespace

bool Servidor::iniciar() {
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.stack_size = 8192;
    cfg.lru_purge_enable = true;  // celulares abrem várias ligações e as largam
    cfg.uri_match_fn = httpd_uri_match_wildcard;
    httpd_handle_t h = nullptr;
    if (httpd_start(&h, &cfg) != ESP_OK) {
        ESP_LOGE(TAG, "Falha ao iniciar");
        return false;
    }
    _httpd = h;
    for (const httpd_method_t metodo : {HTTP_GET, HTTP_POST}) {
        httpd_uri_t rota = {};
        rota.uri = "/*";
        rota.method = metodo;
        rota.handler = aoPedir;
        rota.user_ctx = &_atender;
        if (httpd_register_uri_handler(h, &rota) != ESP_OK) return false;
    }
    return true;
}

Servidor::~Servidor() {
    if (_httpd) httpd_stop(_httpd);
}

bool iniciarDns(const uint8_t ip[4]) {
    std::memcpy(ipDns, ip, sizeof(ipDns));
    const int s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s < 0) return false;
    sockaddr_in local = {};
    local.sin_family = AF_INET;
    local.sin_port = htons(53);
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(s, reinterpret_cast<sockaddr*>(&local), sizeof(local)) != 0 ||
        xTaskCreate(tarefaDns, "dns", 4096, reinterpret_cast<void*>(static_cast<intptr_t>(s)), 1,
                    nullptr) != pdPASS) {
        close(s);
        return false;
    }
    return true;
}
