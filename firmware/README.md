# Firmware — etapa 5

Na Waveshare ESP32-S3-Touch-LCD-3.5, mostra a letra da música que está tocando no Spotify, com letras do [LRCLIB](https://lrclib.net). Acompanha pausa, avanço e troca de faixa.

## Preparar o Spotify (uma vez)

1. No GitHub, em *Settings > Pages* deste repositório, escolha *Deploy from a branch*, `main` e a pasta `/docs`. Isso publica a página que conclui o login, em `https://kramekjvp.github.io/Karaoke_Spotify/`.
2. No [Spotify Developer Dashboard](https://developer.spotify.com/dashboard), adicione esse endereço às Redirect URIs do seu app, idêntico, com a barra no final.

Em uma cópia do projeto, o endereço é outro: ajuste também `PAGINA_LOGIN` em `src/config.hpp`.

## Gravar na placa

1. Instale a extensão PlatformIO no VS Code e abra a pasta `firmware`.
2. Conecte a placa com um cabo USB de dados.
3. Execute:

```bash
pio run -t upload -t monitor
```

Se a placa não for reconhecida, segure BOOT, aperte e solte RESET, solte BOOT e tente de novo.

## Configurar pelo celular

1. **Wi-Fi:** leia o QR code da tela para entrar na rede `Letras-xxxx`. O formulário abre sozinho; se não abrir, acesse `192.168.4.1`. Informe a rede (de 2,4 GHz), a senha e o Client ID do seu app no Spotify. O aparelho reinicia.
2. **Spotify:** volte o celular para o seu Wi-Fi, leia o novo QR code e autorize.

O login vence 6 meses depois da autorização; o QR code volta a aparecer, e basta repetir o passo 2. Para trocar a rede ou o Client ID, segure o botão BOOT por 3 segundos e solte.

Se o celular não alcançar o aparelho no passo 2, confira se os dois estão na mesma rede. Redes de convidados costumam impedir que os aparelhos se vejam.

## O que conferir na tela

- Texto na horizontal e sem espelhamento. Se estiver de cabeça para baixo, troque `setRotation(1)` por `3` em `src/placa.cpp`.
- Fundo na cor da capa e texto branco. Texto escuro sobre fundo claro indica `cfg.invert` trocado; vermelho no lugar de azul indica `cfg.rgb_order`.
- Ao mudar de verso, o texto sobe sem trancos. Se ficar ruim, `DESLIZAR_MS = 0` em `src/main.cpp` faz a troca direta.
- Numa música sem letra, a capa inteira, com título e artista ao lado.
- Acentos legíveis, frase longa em várias linhas e troca de linha sem piscar.
- Mensagens em ordem: "Conectando ao Wi-Fi...", "Buscando letra..." e a letra; com o Spotify parado, "Nada tocando". Com senha errada ou rede inexistente, o motivo aparece embaixo e, após 1 minuto, o portal reabre.
- Pausar mostra o símbolo de pausa e congela a letra; trocar de faixa troca a letra. Cada um leva até 3 s, ou 10 s se estava parado há mais de um minuto.
- Sincronia: se a letra estiver sempre adiantada ou atrasada, mude `AJUSTE_MS` em `src/config.hpp`.

## Testar sem a placa

Precisa de CMake, um compilador C++ e cópias da [LovyanGFX](https://github.com/lovyan03/LovyanGFX) e da [ArduinoJson](https://github.com/bblanchon/ArduinoJson). O simulador usa o mesmo código de desenho e gera um PNG por tela; passe um JPEG para ver a tela da capa (`./build/simulador capa.jpg`).

```bash
cmake -B build -DLOVYANGFX=/caminho/LovyanGFX -DARDUINOJSON=/caminho/ArduinoJson && cmake --build build
```

```bash
./build/teste_texto && ./build/teste_letra && ./build/teste_spotify && ./build/teste_web && ./build/simulador
```

Para testar a busca real de uma música pelo PC (usa o `curl`):

```bash
./build/buscar "Tempo Perdido" "Legião Urbana" 302
```

## Arquivos

| Arquivo | Papel |
| --- | --- |
| `src/placa.*` | Pinos, reset pelo expansor TCA9554, display e luz de fundo |
| `src/tela.*`, `src/logo.hpp` | Layout e desenho de um quadro; ícone do Spotify |
| `src/capa.*`, `src/abrir_capa.*` | Cor do fundo e redução da capa; leitura do JPEG |
| `src/texto.*` | Quebra de linha em UTF-8, independente da tela |
| `src/main.cpp` | Tarefas de rede e de tela, botão BOOT |
| `src/config.hpp` | Endereço da página de login e ajuste de sincronia |
| `src/portal.*` | Formulário de configuração do Wi-Fi |
| `src/login.*` | Login no Spotify pelo celular (PKCE) |
| `src/web.*`, `src/servidor.*` | Páginas e DNS do portal; servidor HTTP |
| `../docs/index.html` | Página HTTPS que repassa o login ao aparelho |
| `src/controlador.*` | Conduz consultas, buscas e novas tentativas |
| `src/spotify.*` | Música atual e renovação do token |
| `src/cofre.*` | Ajustes e token na memória interna (NVS) |
| `src/estado.*` | Máquina de estados: decide o que mostrar |
| `src/letra.*` | Leitura do LRC e verso de cada instante |
| `src/lrclib.*` | Busca da letra e limpeza do título |
| `src/http.hpp`, `src/rede.*` | Pedidos HTTP; Wi-Fi e HTTPS |
| `simulador/demo.hpp` | Telas de exemplo do simulador |
| `src/fontes.*` | Fontes com acentos, geradas por `ferramentas/gerar_fontes.py` |

As fontes cobrem ASCII, Latin-1 (português, espanhol, francês, alemão) e alguns sinais. Alfabetos como japonês e cirílico aparecem como retângulos.
