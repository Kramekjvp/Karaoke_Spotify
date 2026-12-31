# BOM (Bill of Materials) — Projeto Spotify Letras

O projeto usa uma única placa, com ESP32-S3, tela e carregador integrados. Saíram da lista o Raspberry Pi (e o cartão SD), o ESP32 WROOM-32, o ILI9488 avulso e os jumpers.

## 1. Placa principal

**Decisão:** ☑ [Waveshare ESP32-S3-Touch-LCD-3.5](https://www.waveshare.com/esp32-s3-touch-lcd-3.5.htm) (sem o sufixo B)

| Característica | Valor |
| --- | --- |
| Processador e memória | ESP32-S3, 16 MB de flash, 8 MB de PSRAM |
| Tela | IPS de 3,5", 320×480, driver ST7796 por SPI |
| Toque | Capacitivo, FT6336 |
| Energia | USB-C e carga de bateria, com AXP2101 |
| Medidas | 92,4 × 61,0 × 11,5 mm (sem a câmera, que é opcional) |
| Furos | 4 × M2, em 72,0 × 48,5 mm |

Dados do [repositório oficial](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-3.5), que também traz esquemático e modelo 3D para projetar a caixa.

**Atenção ao nome na compra.** Estas são outras placas, com driver ou processador diferente:

- ESP32-S3-Touch-LCD-3.5**B**: driver AXS15231B por QSPI
- ESP32-Touch-LCD-3.5 (sem **S3**): ESP32 comum, com menos PSRAM
- ESP32-S3-Touch-LCD-3.5-**C**: mesma eletrônica, mas com caixa e câmera incluídas

**Por que ela:** o ST7796 por SPI é bem suportado pela biblioteca LovyanGFX. A alternativa da Elecrow usa o ST77922 por QSPI, mais trabalhoso de programar.

## 2. Demais itens

| Item | Requisito | Quando |
| --- | --- | --- |
| Cabo USB | De dados, compatível com a placa | Desde o início |
| Fonte USB 5 V | 1 A ou mais | Desde o início |
| Bateria Li-Po 3,7 V com proteção | Cerca de 2000 mAh; conferir conector **e polaridade** da placa | Etapa 6 |
| Caixa impressa em 3D | Conforme as medidas da placa e da bateria | Etapa 6 |

Autonomia estimada: 6 a 7 h com 2000 mAh, supondo consumo médio de 250 mA. É preciso medir no aparelho real.

## 3. Infraestrutura

- Rede Wi-Fi de **2,4 GHz** (o ESP32-S3 não usa 5 GHz).
- Conta Spotify Premium.
- Hospedagem HTTPS estática para o login (por exemplo, GitHub Pages).

## Preços

Não há preços aqui porque nenhum foi conferido. Consulte as lojas antes de fechar a compra e some frete e impostos nas importadas.
