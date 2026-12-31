#include "cofre.hpp"

#include <esp_log.h>
#include <nvs.h>

namespace {

const char* TAG = "cofre";
constexpr const char* ESPACO = "letras";
constexpr const char* CHAVE_TOKEN = "token";
constexpr const char* CHAVE_INICIAL = "inicial";

std::string ler(nvs_handle_t nvs, const char* chave) {
    size_t tamanho = 0;  // inclui o terminador
    if (nvs_get_str(nvs, chave, nullptr, &tamanho) != ESP_OK || tamanho == 0) return "";
    std::string s(tamanho, '\0');
    if (nvs_get_str(nvs, chave, &s[0], &tamanho) != ESP_OK) return "";
    s.resize(tamanho - 1);
    return s;
}

}  // namespace

std::string cofre::lerToken(const std::string& inicial) {
    nvs_handle_t nvs;
    if (nvs_open(ESPACO, NVS_READWRITE, &nvs) != ESP_OK) return inicial;
    std::string token = ler(nvs, CHAVE_TOKEN);
    if (token.empty() || ler(nvs, CHAVE_INICIAL) != inicial) {
        token = inicial;
        // O token vai primeiro: se a energia cair no meio, isto se repete.
        if (nvs_set_str(nvs, CHAVE_TOKEN, inicial.c_str()) != ESP_OK ||
            nvs_set_str(nvs, CHAVE_INICIAL, inicial.c_str()) != ESP_OK ||
            nvs_commit(nvs) != ESP_OK) {
            ESP_LOGE(TAG, "Falha ao gravar o token");
        }
    }
    nvs_close(nvs);
    return token;
}

void cofre::guardarToken(const std::string& token) {
    nvs_handle_t nvs;
    if (nvs_open(ESPACO, NVS_READWRITE, &nvs) != ESP_OK) return;
    if (nvs_set_str(nvs, CHAVE_TOKEN, token.c_str()) != ESP_OK || nvs_commit(nvs) != ESP_OK) {
        ESP_LOGE(TAG, "Falha ao gravar o token");
    }
    nvs_close(nvs);
}
