# BOM (Bill of Materials) — Projeto Spotify Letras

O projeto usa uma única placa, com ESP32-S3, tela e carregador integrados. Saíram da lista o Raspberry Pi (e o cartão SD), o ESP32 WROOM-32, o ILI9488 avulso e os jumpers.

## 1. Placa principal

**Decisão:** ☑ ESP32-S3 com PSRAM e tela de 3,5" integrada. ☐ Modelo exato, a escolher.

| Requisito | Por quê |
| --- | --- |
| ESP32-S3 com PSRAM | Um quadro de 480×320 em 16 bits ocupa cerca de 300 KB, além de HTTPS e letra |
| Tela 480×320 com driver documentado | O driver define a biblioteca e a configuração do firmware |
| Conector e carregador de bateria Li-Po | Evita um módulo de carga separado |
| USB | Alimentação e gravação do firmware |
| Toque (opcional) | Útil para configuração; não é necessário para a letra |

Candidatas:

| Modelo | O que se sabe | Conferir antes de comprar |
| --- | --- | --- |
| [Elecrow 3,5" ESP32-S3](https://openelab.io/products/elecrow-3-5-inch-esp32-s3-capacitive-ips-touch-display) | IPS 320×480, carregador de bateria, cerca de 54,5 × 101,5 × 10 mm (dados do revendedor) | PSRAM, driver da tela |
| [Waveshare ESP32-S3-Touch-LCD-3.5](https://docs.waveshare.com/ESP32-S3-Touch-LCD-3.5) | Carga e gestão de bateria pelo AXP2101 | PSRAM, dimensões, driver da tela |

## 2. Demais itens

| Item | Requisito | Quando |
| --- | --- | --- |
| Cabo USB | De dados, compatível com a placa | Desde o início |
| Fonte USB 5 V | 1 A ou mais | Desde o início |
| Bateria Li-Po 3,7 V com proteção | Cerca de 2000 mAh; conferir conector **e polaridade** da placa | Etapa 5 |
| Caixa impressa em 3D | Conforme as medidas da placa e da bateria | Etapa 5 |

Autonomia estimada: 6 a 7 h com 2000 mAh, supondo consumo médio de 250 mA. É preciso medir no aparelho real.

## 3. Infraestrutura

- Rede Wi-Fi de **2,4 GHz** (o ESP32-S3 não usa 5 GHz).
- Conta Spotify Premium.
- Hospedagem HTTPS estática para o login (por exemplo, GitHub Pages).

## Preços

Não há preços aqui porque nenhum foi conferido. Consulte as lojas antes de fechar a compra e some frete e impostos nas importadas.
