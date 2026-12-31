// Mostra a letra da música que está tocando no Spotify.
#include <driver/gpio.h>
#include <esp_log.h>
#include <esp_random.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <mbedtls/md.h>

#include <mutex>

#include "abrir_capa.hpp"
#include "cofre.hpp"
#include "config.hpp"
#include "controlador.hpp"
#include "login.hpp"
#include "placa.hpp"
#include "portal.hpp"
#include "rede.hpp"
#include "servidor.hpp"
#include "tela.hpp"

static const char* TAG = "letras";

static Placa placa;
static LGFX_Sprite quadroMemoria(&placa);  // evita piscar: desenha fora da tela
static LGFX_Sprite faixa(&placa);          // o verso que sai e, abaixo, o que entra
static bool usaSprite = false;
static bool usaFaixa = false;
constexpr int DESLIZAR_MS = 300;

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
static std::string sortearCodigo(size_t tamanho) {
    static const char LETRAS[] = "abcdefghjkmnpqrstuvwxyz23456789";  // sem i, l, o, 0 e 1
    std::string s;
    for (; tamanho > 0; --tamanho) s += LETRAS[esp_random() % (sizeof(LETRAS) - 1)];
    return s;
}

[[noreturn]] static void pararComErro(const char* detalhe) {
    ESP_LOGE(TAG, "%s", detalhe);
    Estado e;
    e.detalhe = detalhe;
    publicar(e);
    for (;;) esperar(60000);
}

// Fica no portal até salvar. Aberto por falha de conexão (com aviso), desiste
// se ninguém entrar em alguns minutos: o roteador pode só ter demorado a voltar.
[[noreturn]] static void rodarPortal(const Ajustes& atuais, const std::string& aviso) {
    constexpr int64_t DESISTIR_MS = 180000;
    Portal portal(atuais, rede::procurar(), aviso, cofre::guardarAjustes);
    Servidor servidor([&](const PedidoWeb& p) { return portal.atender(p); });

    Estado e;
    e.fase = Fase::Portal;
    e.detalhe = aviso;
    // O nome muda a cada vez para o celular não insistir na senha anterior.
    e.redePonto = "Letras-" + sortearCodigo(4);
    e.senhaPonto = sortearCodigo(10);
    if (!rede::abrirPonto(e.redePonto, e.senhaPonto) || !servidor.iniciar()) {
        pararComErro("Falha ao abrir o portal");
    }
    if (!iniciarDns(rede::IP_PONTO)) ESP_LOGW(TAG, "Sem DNS; abra 192.168.4.1");
    publicar(e);

    for (int64_t ultimoUso = agoraMs(); !portal.concluido(); esperar(200)) {
        if (aviso.empty() || rede::aparelhosNoPonto() > 0) ultimoUso = agoraMs();
        if (agoraMs() - ultimoUso > DESISTIR_MS) esp_restart();
    }
    esperar(2000);  // tempo de a página de confirmação chegar ao celular
    esp_restart();
}

static Login::Sha256 calcularSha256(const std::string& s) {
    Login::Sha256 resumo = {};
    mbedtls_md(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),
               reinterpret_cast<const unsigned char*>(s.data()), s.size(), resumo.data());
    return resumo;
}

// Mostra o QR code até alguém entrar no Spotify ou o Wi-Fi cair.
static void fazerLogin(Spotify& spotify, Controlador& controlador, const std::string& clientId,
                       std::string aviso) {
    Login login(clientId, PAGINA_LOGIN, {esp_fill_random, calcularSha256});
    Servidor servidor([&](const PedidoWeb& p) { return login.atender(p); });
    if (!servidor.iniciar()) {
        esperar(5000);
        return;
    }
    while (rede::conectado()) {
        const std::string ip = rede::ip();
        login.definirIp(ip);
        controlador.mostrarLogin(ip, aviso);
        Login::Retorno r;
        if (login.retirar(r)) {
            if (r.codigo.empty()) {
                aviso = "O acesso não foi autorizado";
            } else {
                const Consulta c = spotify.entrar(r.codigo, r.verificador, PAGINA_LOGIN, agoraMs());
                if (c.tipo == Consulta::Ok) return;
                aviso = "O login falhou. Tente de novo";
                ESP_LOGW(TAG, "Login: %s", c.detalhe.c_str());
            }
        }
        esperar(300);
    }
}

static void tarefaRede(void*) {
    if (!cofre::iniciar()) pararComErro("Falha na memória interna");
    if (!rede::iniciar()) pararComErro("Falha ao ligar o Wi-Fi");
    static const Ajustes ajustes = cofre::lerAjustes();
    const cofre::PedidoPortal pedido = cofre::retirarPedidoPortal();
    if (pedido.existe || ajustes.rede.empty()) rodarPortal(ajustes, pedido.aviso);
    if (!rede::conectar(ajustes.rede, ajustes.senha)) pararComErro("Falha ao ligar o Wi-Fi");

    // A conexão com a API fica aberta; as outras são raras e fecham ao terminar.
    static rede::Conexao api;
    static Spotify spotify(
        [](const PedidoHttp& p) {
            if (p.formulario.empty()) return api.pedir(p);
            return rede::Conexao().pedir(p);
        },
        ajustes.clientId, cofre::lerToken(), cofre::guardarToken);
    static std::string avisoLogin;
    static Controlador controlador({
        [](int64_t agora) {
            const Consulta c = spotify.consultar(agora);
            avisoLogin = c.detalhe;
            return c;
        },
        [](const Musica& m) {
            rede::Conexao lrclib;
            return buscarLetra(m, [&](const PedidoHttp& p) { return lrclib.pedir(p); });
        },
        agoraMs,
        publicar,
        [](const std::string& url) {
            const RespostaHttp r = rede::Conexao().pedir({url});
            return r.status == 200 ? abrirCapa(r.corpo) : nullptr;
        },
    });

    constexpr int TENTAR_S = 60;  // sem nunca conectar, abre o portal
    bool jaConectou = false;
    for (int segundos = 0;;) {
        if (rede::conectado()) {
            jaConectou = true;
            segundos = 0;
            const int64_t espera = controlador.passo();
            if (controlador.precisaLogin()) {
                fazerLogin(spotify, controlador, ajustes.clientId, avisoLogin);
            } else {
                esperar(espera);
            }
            continue;
        }
        const std::string motivo = rede::motivo();
        controlador.semWifi(motivo);
        if (++segundos % 5 == 0) rede::reconectar();
        if (!jaConectou && segundos >= TENTAR_S) {
            cofre::pedirPortal(motivo.empty() ? "Sem conexão com o Wi-Fi" : motivo);
            esp_restart();
        }
        esperar(1000);
    }
}

// ------------------------------------------------------------------ botão ----
// BOOT por 3 s reabre o portal. Age ao soltar: apertado durante a partida, esse
// botão põe o chip em modo de gravação. Devolve se já pode soltar.
static bool verificarBotao() {
    constexpr int64_t SEGURAR_MS = 3000;
    static int64_t desde = -1;
    if (gpio_get_level(static_cast<gpio_num_t>(pinos::BOTAO_BOOT)) == 0) {
        if (desde < 0) desde = agoraMs();
        return agoraMs() - desde >= SEGURAR_MS;
    }
    if (desde >= 0 && agoraMs() - desde >= SEGURAR_MS) {
        cofre::pedirPortal("");
        esperar(100);
        esp_restart();
    }
    desde = -1;
    return false;
}

static void prepararBotao() {
    gpio_config_t cfg = {};
    cfg.pin_bit_mask = 1ULL << pinos::BOTAO_BOOT;
    cfg.mode = GPIO_MODE_INPUT;
    cfg.pull_up_en = GPIO_PULLUP_ENABLE;
    gpio_config(&cfg);
}

// ---------------------------------------------------------- tarefa de tela ----
// Sobe o verso que estava na tela enquanto o novo entra por baixo. Só a área
// dos versos é enviada; o rodapé fica parado.
static void deslizarPara(const Quadro& q) {
    quadroMemoria.pushSprite(&faixa, 0, 0);
    desenharVersos(faixa, q, ALTURA_VERSOS);
    placa.setClipRect(0, 0, placa.width(), ALTURA_VERSOS);
    const int64_t inicio = agoraMs();
    for (int64_t t; (t = agoraMs() - inicio) < DESLIZAR_MS;) {
        const float falta = 1.0f - static_cast<float>(t) / DESLIZAR_MS;
        faixa.pushSprite(0, -static_cast<int>(ALTURA_VERSOS * (1.0f - falta * falta * falta)));
        esperar(1);
    }
    placa.clearClipRect();
}

static void mostrar(const Quadro& antigo, const Quadro& q) {
    if (!usaSprite) {
        desenharQuadro(placa, q);
        return;
    }
    if (q.duracaoS > 0 && antigo.mesmoSemRodape(q)) {  // passou um segundo ou pausou
        desenharRodape(quadroMemoria, q);
        placa.setClipRect(0, ALTURA_VERSOS, placa.width(), placa.height() - ALTURA_VERSOS);
        quadroMemoria.pushSprite(0, 0);
        placa.clearClipRect();
        return;
    }
    if (usaFaixa && antigo.avancaPara(q)) deslizarPara(q);
    desenharQuadro(quadroMemoria, q);
    quadroMemoria.pushSprite(0, 0);
}

void setup() {
    if (!placa.iniciar()) ESP_LOGE(TAG, "Display ou expansor TCA9554 nao respondeu");
    quadroMemoria.setPsram(true);
    quadroMemoria.setColorDepth(16);
    usaSprite = quadroMemoria.createSprite(placa.width(), placa.height()) != nullptr;
    if (!usaSprite) ESP_LOGW(TAG, "Sem PSRAM para o quadro; desenhando direto na tela");
    faixa.setPsram(true);
    faixa.setColorDepth(16);
    usaFaixa = usaSprite && faixa.createSprite(placa.width(), 2 * ALTURA_VERSOS) != nullptr;
    prepararBotao();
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
    // Meia transição de antecedência: o verso chega ao lugar na hora de cantar.
    Quadro q = montarQuadro(copia, agoraMs(), AJUSTE_MS + DESLIZAR_MS / 2);
    if (verificarBotao()) {
        q = Quadro{};
        q.estilo = Quadro::Aviso;
        q.titulo = "Letras";
        q.atual = "Solte o botão para configurar";
    }
    if (primeira || q != naTela) {
        mostrar(naTela, q);
        naTela = std::move(q);
        primeira = false;
    }
    esperar(30);
}
