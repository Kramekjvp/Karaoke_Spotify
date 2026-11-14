# BOM (Bill of Materials) — Projeto Spotify Letras

Lista de componentes necessários, com opções e os requisitos técnicos de cada uma. Nenhuma decisão está fechada aqui além do que já definimos (ESP32 + TFT colorido) — o objetivo é você escolher com base nos requisitos.

> **Antes de comprar qualquer coisa:** seu projeto do console Doom portátil também usa ESP32 + tela SPI (ILI9341/ST7789) e um Raspberry Pi. Vale checar se dá pra reaproveitar essas peças aqui (ao menos pra prototipar), lembrando que os dois projetos vão disputar o mesmo hardware se rodarem ao mesmo tempo.

---

## 1. Microcontrolador — ESP32 (já decidido; falta o modelo)

| Opção | Especificações | Requisitos | Faixa de preço\* |
| --- | --- | --- | --- |
| **ESP32 DevKit V1 / DevKitC (WROOM-32)** | Dual-core 240MHz, 4MB flash, **sem** PSRAM, 30 ou 38 pinos | USB micro (alimentação + programação via CP2102/CH340), 5V de entrada, 3.3V lógica | R$25–45 |
| **ESP32-S3 DevKit** | Dual-core 240MHz, 512KB SRAM + PSRAM (4-8MB conforme modelo), USB nativo (muitas vezes USB-C) | Mesmo esquema de alimentação, mas exige driver USB-C em alguns modelos | R$40–70 |

**Requisito prático pro nosso caso:** só precisamos exibir texto (sem imagens/animação pesada), então o **WROOM-32 padrão já é suficiente** — a PSRAM do S3 só compensaria se quiséssemos um framebuffer completo da tela ou fontes muito grandes.

**Decisão:** ☑ WROOM-32

---

## 2. Display TFT colorido (SPI)

| Opção | Resolução | Requisitos | Faixa de preço\* |
| --- | --- | --- | --- |
| **ST7789 1.3"–1.54"** | 240×240 | SPI (MOSI, SCK, CS, DC, RST), 3.3V, sem controlador de toque | R$25–40 |
| **ILI9341 2.4"–2.8"** | 320×240 | SPI, 3.3V (alguns módulos aceitam 5V com regulador on-board), opcional touch resistivo | R$35–60 |
| **ILI9488 3.5"** | 480×320 | SPI, exige mais RAM/tempo de renderização (framebuffer maior) | R$55–90 |

**Pinos necessários no ESP32, independente do modelo:** MOSI, SCK (clock), CS (chip select), DC (data/command), RST (reset) e, se o módulo tiver luz de fundo controlável, um pino extra pro BL (backlight) — 5 a 6 GPIOs livres, fora os usados pelo WiFi (que já são internos, não ocupam pino).

**Ponto a favor do ILI9341:** é o mesmo já usado no projeto Doom — mais fácil de já ter a biblioteca `TFT_eSPI` configurada e testada, e a tela maior ajuda a mostrar 2-3 linhas de letra por vez (útil pro modo sem sincronismo, com scroll).

**Decisão:** ☑ ILI9488 3.5"

---

## 3. "Cérebro" da rede local — Raspberry Pi ou alternativa

> O projeto Doom pivotou pra dois ESP32 (sem Raspberry Pi), então a ideia de reaproveitar peças entre os dois projetos não se aplica mais aqui.

**Contexto importante:** o Raspberry Pi Zero 2 W está em desabastecimento **mundial** desde meados de 2026 — não é só disponibilidade no Brasil. A própria Raspberry Pi confirmou que o gargalo é na fabricação do substrato dos chips, disputado pelo boom de aceleradores de IA; previsão de melhora era "segunda metade de 2026", mas até meados de setembro ainda não tinha normalizado. Onde ainda aparece à venda, o preço costuma estar de 2 a 3x o valor de tabela.

Como nosso backend **não usa nada específico do Raspberry Pi** (sem câmera, sem GPIO físico — tudo é Python + Flask + requests conversando por WiFi), qualquer placa Linux com `apt`/`pip` funciona igual. Isso abre outras opções, não só concorrentes diretos:

| Opção | Specs | Requisitos / observação | Situação |
| --- | --- | --- | --- |
| **Raspberry Pi 3 Model A+ (ou o Model B, mais comum no Brasil)** | Mesma família de chip do Zero 2 W (4× Cortex-A53), 512MB RAM | Roda Raspberry Pi OS **sem nenhuma adaptação** — mesmo SO, mesmas bibliotecas | Em estoque, \~US$25 de tabela |
| **Orange Pi Zero 2W** | Allwinner H618, 4× Cortex-A53 1.5GHz, 1-4GB RAM, WiFi5/BT5 | Roda Debian/Ubuntu/Armbian (não é Raspberry Pi OS) — mas como não usamos nada Pi-específico, não é problema pra gente; mais RAM que qualquer Pi Zero | Mais fácil de achar, \~US$13 de tabela (import costuma vir mais caro) |
| **Luckfox Lyra Zero W** | Rockchip RK3506B, 3 núcleos 1.2GHz, 512MB RAM | Linux Buildroot (sem `apt` tradicional) — mais trabalhoso de configurar Python/pip; sem HDMI nem Ethernet | Disponível, mas configuração mais avançada |
| **Radxa Zero 3W** | Rockchip RK3566, 4× Cortex-A55 1.6GHz, até 8GB RAM — a mais potente da lista | Só via importação direta (Radxa/AliExpress), semanas de espera | Não recomendado dado o prazo da disciplina |
| **Raspberry Pi Zero W (original, 1 núcleo)** | Só 1 núcleo ARM11 — 4-5x mais lento que o Zero 2 W | Mesmo formato do Zero 2 W; nossa carga é leve (só polling HTTP), então pode dar conta mesmo sendo mais fraco | Ainda em estoque |

**Minha recomendação, dado nosso caso:** o **Raspberry Pi 3 Model A+/B** é a aposta mais segura — mesmo chip, mesmo SO, zero fricção, e costuma ser o mais fácil de achar no Brasil (é vendido em altíssimo volume há anos). O **Orange Pi Zero 2W** é uma alternativa válida se ele estiver mais barato/disponível — só significa instalar um Debian genérico em vez do Raspberry Pi OS, o que não muda nada pro nosso backend.

**Decisão:** ☐ Pi 3 A+/B ☐ Orange Pi Zero 2W ☐ Zero 2 W (se achar) ☐ Outro

---

## 4. Cabos, alimentação e outros

Como a comunicação entre o Raspberry Pi e o ESP32 é via WiFi (rede local), **não tem fiação direta entre os dois** — só o ESP32 se conecta fisicamente ao display.

| Item | Requisito | Observação |
| --- | --- | --- |
| Cabo USB (ESP32) | USB-A para micro-USB ou USB-C, conforme a placa | Também serve pra programar via Arduino IDE |
| Jumpers fêmea-fêmea | \~6 unidades | Ligar o display TFT ao ESP32 |
| Fonte USB 5V | 1 pro ESP32 (\~1A já basta), 1 pro Raspberry Pi (2.5A pro Zero 2 W / 3A pro Pi 4) | Pode usar carregador de celular comum |
| Cartão microSD | Só se for usar Raspberry Pi novo (não reaproveitado) | 8-32GB, Classe 10 ou A1 |
| Roteador/rede WiFi 2.4GHz | Obrigatório | **ESP32 não conecta em rede 5GHz** — confirma que seu roteador tem banda 2.4GHz disponível |
| Protoboard (opcional) | — | Só pra prototipar antes de soldar/montar definitivo |

---

## Observação sobre os preços

Os valores são faixas aproximadas pra lojas brasileiras (tipo Filipeflop, Robocore, Curto Circuito) — não confirmei preço exato de cada modelo agora, então vale conferir direto nas lojas antes de fechar a compra.