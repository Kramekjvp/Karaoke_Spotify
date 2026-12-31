// Etapa 2: conecta ao Wi-Fi, busca no LRCLIB a letra da música definida em
// config.hpp e avança as linhas pelo relógio local.
#include <esp_log.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <algorithm>
#include <mutex>

#include "config.hpp"
#include "estado.hpp"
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

static void publicar(Estado novo) {
    std::lock_guard<std::mutex> l(trava);
    estado = std::move(novo);
}

static void esperar(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }

// ---------------------------------------------------------- tarefa de rede ----
static void esperarWifi() {
    for (int segundos = 0; !rede::conectado(); ++segundos) {
        Estado e;
        e.detalhe = rede::motivo();
        publicar(e);
        if (segundos % 5 == 4) rede::reconectar();
        esperar(1000);
    }
}

static void tarefaRede(void*) {
    if (!rede::iniciar(WIFI_REDE, WIFI_SENHA)) {
        ESP_LOGE(TAG, "Falha ao ligar o Wi-Fi");
        Estado e;
        e.detalhe = "Falha ao ligar o Wi-Fi";
        publicar(e);
        vTaskDelete(nullptr);
        return;
    }

    ResultadoBusca resultado;
    for (int esperaS = 10;; esperaS = std::min(esperaS * 2, 300)) {
        esperarWifi();
        Estado e;
        e.musica = MUSICA;
        e.fase = Fase::Buscando;
        publicar(e);
        resultado = buscarLetra(MUSICA, rede::get);
        if (resultado.tipo != ResultadoBusca::Falha) break;
        e.fase = Fase::Erro;
        e.detalhe = "Nova tentativa em " + std::to_string(esperaS) + " s";
        publicar(e);
        esperar(esperaS * 1000);
    }

    Estado e;
    e.musica = MUSICA;
    e.fase = resultado.tipo == ResultadoBusca::Achou          ? Fase::ComLetra
             : resultado.tipo == ResultadoBusca::Instrumental ? Fase::Instrumental
                                                              : Fase::SemLetra;
    e.letra = std::make_shared<const Letra>(std::move(resultado.letra));
    ESP_LOGI(TAG, "Letra: %u versos, sincronizada: %d", (unsigned)e.letra->versos.size(),
             e.letra->sincronizada);

    // Sem o Spotify, a "música" começa agora e se repete ao terminar.
    for (;;) {
        e.inicioMs = agoraMs();
        publicar(e);
        esperar(MUSICA.duracaoS * 1000);
        if (!rede::conectado()) rede::reconectar();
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
    Quadro q = montarQuadro(copia, agoraMs());
    if (primeira || q != naTela) {
        mostrar(q);
        naTela = std::move(q);
        primeira = false;
    }
    esperar(30);
}
