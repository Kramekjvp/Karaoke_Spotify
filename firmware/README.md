# Firmware — etapa 3

Na Waveshare ESP32-S3-Touch-LCD-3.5, mostra a letra da música que está tocando no Spotify, com letras do [LRCLIB](https://lrclib.net). Acompanha pausa, avanço e troca de faixa.

## Gravar na placa

1. Instale a extensão PlatformIO no VS Code e abra a pasta `firmware`.
2. Copie `src/secrets.exemplo.h` para `src/secrets.h` e preencha a rede (de 2,4 GHz) e a senha. O git ignora esse arquivo; nunca coloque a senha em outro.
3. Com a variável `SPOTIFY_CLIENT_ID` definida (veja [DOCUMENTACAO.md](../DOCUMENTACAO.md)), rode `python spotify_auth.py --esp32` na raiz do projeto. Ele abre o login e preenche os dados do Spotify no `secrets.h`.
4. Conecte a placa com um cabo USB de dados.
5. Execute:

```bash
pio run -t upload -t monitor
```

O login vence 6 meses depois da autorização. Quando a tela mostrar "Entre no Spotify", repita os passos 3 e 5.

Se a placa não for reconhecida, segure BOOT, aperte e solte RESET, solte BOOT e tente de novo.

## O que conferir na tela

- Texto na horizontal e sem espelhamento. Se estiver de cabeça para baixo, troque `setRotation(1)` por `3` em `src/placa.cpp`.
- Fundo preto e linha atual verde. Fundo branco indica `cfg.invert` trocado; verde certo com vermelho e azul trocados indica `cfg.rgb_order`.
- Acentos legíveis, frase longa em várias linhas e troca de linha sem piscar.
- Mensagens em ordem: "Conectando ao Wi-Fi...", "Buscando letra..." e a letra; com o Spotify parado, "Nada tocando". Com senha errada ou rede inexistente, o motivo aparece embaixo.
- Pausar mostra o símbolo de pausa e congela a letra; trocar de faixa troca a letra. Cada um leva até 3 s, ou 10 s se estava parado há mais de um minuto.
- Sincronia: se a letra estiver sempre adiantada ou atrasada, mude `AJUSTE_MS` em `src/config.hpp`.

## Testar sem a placa

Precisa de CMake, um compilador C++ e cópias da [LovyanGFX](https://github.com/lovyan03/LovyanGFX) e da [ArduinoJson](https://github.com/bblanchon/ArduinoJson). O simulador usa o mesmo código de desenho e gera um PNG por tela.

```bash
cmake -B build -DLOVYANGFX=/caminho/LovyanGFX -DARDUINOJSON=/caminho/ArduinoJson && cmake --build build
```

```bash
./build/teste_texto && ./build/teste_letra && ./build/teste_spotify && ./build/simulador
```

Para testar a busca real de uma música pelo PC (usa o `curl`):

```bash
./build/buscar "Tempo Perdido" "Legião Urbana" 302
```

## Arquivos

| Arquivo | Papel |
| --- | --- |
| `src/placa.*` | Pinos, reset pelo expansor TCA9554, display e luz de fundo |
| `src/tela.*` | Layout e desenho de um quadro |
| `src/texto.*` | Quebra de linha em UTF-8, independente da tela |
| `src/main.cpp` | Tarefas de rede e de tela |
| `src/config.hpp`, `src/secrets.h` | Ajuste de sincronia; Wi-Fi e dados do Spotify |
| `src/controlador.*` | Conduz consultas, buscas e novas tentativas |
| `src/spotify.*` | Música atual e renovação do token |
| `src/cofre.*` | Token na memória interna (NVS) |
| `src/estado.*` | Máquina de estados: decide o que mostrar |
| `src/letra.*` | Leitura do LRC e verso de cada instante |
| `src/lrclib.*` | Busca da letra e limpeza do título |
| `src/http.hpp`, `src/rede.*` | Pedidos HTTP; Wi-Fi e HTTPS |
| `simulador/demo.hpp` | Telas de exemplo do simulador |
| `src/fontes.*` | Fontes com acentos, geradas por `ferramentas/gerar_fontes.py` |

As fontes cobrem ASCII, Latin-1 (português, espanhol, francês, alemão) e alguns sinais. Alfabetos como japonês e cirílico aparecem como retângulos.
