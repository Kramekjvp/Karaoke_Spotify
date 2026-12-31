// Etapa 1: textos fixos na tela, com acentos e quebra de linha.
#include <esp_log.h>

#include "demo.hpp"
#include "placa.hpp"
#include "tela.hpp"

static const char* TAG = "letras";
static constexpr uint32_t INTERVALO_MS = 3000;

static Placa placa;
static LGFX_Sprite quadroMemoria(&placa);  // evita piscar: desenha fora da tela
static bool usaSprite = false;

static void mostrar(const Quadro& q) {
    if (usaSprite) {
        desenharQuadro(quadroMemoria, q);
        quadroMemoria.pushSprite(0, 0);
    } else {
        desenharQuadro(placa, q);
    }
}

void setup() {
    if (!placa.iniciar()) ESP_LOGE(TAG, "Display ou expansor TCA9554 nao respondeu");
    quadroMemoria.setPsram(true);
    quadroMemoria.setColorDepth(16);
    usaSprite = quadroMemoria.createSprite(placa.width(), placa.height()) != nullptr;
    if (!usaSprite) ESP_LOGW(TAG, "Sem PSRAM para o quadro; desenhando direto na tela");
}

void loop() {
    static size_t indice = 0;
    mostrar(DEMO[indice]);
    indice = (indice + 1) % DEMO_TOTAL;
    lgfx::delay(INTERVALO_MS);
}
