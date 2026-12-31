// Mostra a letra da música que está tocando no Spotify.
#include <esp_log.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <mutex>

#include "cofre.hpp"
#include "config.hpp"
#include "controlador.hpp"
#include "placa.hpp"
#include "rede.hpp"
#include "tela.hpp"

static const char* TAG = "letras";

static Placa placa;
static LGFX_Sprite quadroMemoria(&placa);  // evita piscar: desenha fora da tela
static bool usaSprite = false;

// Escrito pela tarefa de rede e lido pela de tela, sempre com a trava.
static std::mutex trava;
static Estado estado;

static int64_t agoraMs() { return esp_timer_get_time() / 1000; }

static void publicar(const Estado& novo) {
    std::lock_guard<std::mutex> l(trava);
    estado = novo;
}

static void esperar(int64_t ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }

// ---------------------------------------------------------- tarefa de rede ----
static void tarefaRede(void*) {
    if (!rede::iniciar(WIFI_REDE, WIFI_SENHA)) {
        ESP_LOGE(TAG, "Falha ao ligar o Wi-Fi");
        Estado e;
        e.detalhe = "Falha ao ligar o Wi-Fi";
        publicar(e);
        vTaskDelete(nullptr);
        return;
    }

    // A conexão com a API fica aberta; as outras são raras e fecham ao terminar.
    static rede::Conexao api;
    static Spotify spotify(
        [](const PedidoHttp& p) {
            if (p.formulario.empty()) return api.pedir(p);
            return rede::Conexao().pedir(p);
        },
        SPOTIFY_CLIENT_ID, cofre::lerToken(SPOTIFY_REFRESH_TOKEN), cofre::guardarToken);
    static Controlador controlador({
        [](int64_t agora) { return spotify.consultar(agora); },
        [](const Musica& m) {
            rede::Conexao lrclib;
            return buscarLetra(m, [&](const PedidoHttp& p) { return lrclib.pedir(p); });
        },
        agoraMs,
        publicar,
    });

    for (int segundos = 0;;) {
        if (rede::conectado()) {
            segundos = 0;
            esperar(controlador.passo());
            continue;
        }
        controlador.semWifi(rede::motivo());
        if (++segundos % 5 == 0) rede::reconectar();
        esperar(1000);
    }
}

// ---------------------------------------------------------- tarefa de tela ----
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
    // Rede no núcleo 0, junto do Wi-Fi; a tela segue no núcleo 1. O TLS pede pilha grande.
    if (xTaskCreatePinnedToCore(tarefaRede, "rede", 12 * 1024, nullptr, 1, nullptr, 0) != pdPASS) {
        ESP_LOGE(TAG, "Sem memoria para a tarefa de rede");
    }
}

void loop() {
    static Quadro naTela;
    static bool primeira = true;
    Estado copia;
    {
        std::lock_guard<std::mutex> l(trava);
        copia = estado;
    }
    Quadro q = montarQuadro(copia, agoraMs(), AJUSTE_MS);
    if (primeira || q != naTela) {
        mostrar(q);
        naTela = std::move(q);
        primeira = false;
    }
    esperar(30);
}
