# Firmware — etapa 1

Mostra textos fixos na Waveshare ESP32-S3-Touch-LCD-3.5, trocando a cada 3 s, para validar tela, acentos e quebra de linha. Ainda não usa Wi-Fi.

## Gravar na placa

1. Instale a extensão PlatformIO no VS Code e abra a pasta `firmware`.
2. Conecte a placa com um cabo USB de dados.
3. Execute:

```bash
pio run -t upload -t monitor
```

Se a placa não for reconhecida, segure BOOT, aperte e solte RESET, solte BOOT e tente de novo.

## O que conferir na tela

- Texto na horizontal e sem espelhamento. Se estiver de cabeça para baixo, troque `setRotation(1)` por `3` em `src/placa.cpp`.
- Fundo preto e linha atual verde. Fundo branco indica `cfg.invert` trocado; verde certo com vermelho e azul trocados indica `cfg.rgb_order`.
- Acentos legíveis, frase longa em várias linhas e troca de tela sem piscar.

## Testar sem a placa

Precisa de CMake, um compilador C++ e uma cópia da [LovyanGFX](https://github.com/lovyan03/LovyanGFX). O simulador usa o mesmo código de desenho e gera um PNG por tela.

```bash
cmake -B build -DLOVYANGFX=/caminho/para/LovyanGFX && cmake --build build
```

```bash
./build/teste_texto && ./build/simulador
```

## Arquivos

| Arquivo | Papel |
| --- | --- |
| `src/placa.*` | Pinos, reset pelo expansor TCA9554, display e luz de fundo |
| `src/tela.*` | Layout e desenho de um quadro |
| `src/texto.*` | Quebra de linha em UTF-8, independente da tela |
| `src/demo.hpp` | Textos de demonstração |
| `src/fontes.*` | Fontes com acentos, geradas por `ferramentas/gerar_fontes.py` |

As fontes cobrem ASCII, Latin-1 (português, espanhol, francês, alemão) e alguns sinais. Alfabetos como japonês e cirílico aparecem como retângulos.
