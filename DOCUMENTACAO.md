# Arquitetura — Projeto Spotify Letras

Gadget de mesa estilo karaokê: mostra numa tela de 3,5" a letra da música que está tocando no Spotify, sincronizada quando possível. Roda inteiro num ESP32-S3, sem Raspberry Pi nem servidor local.

**Estado atual:** o protótipo em Python funciona no PC e serve de referência. O [firmware](firmware/README.md) está na etapa 5: mostra a letra da música que está tocando no Spotify, com o Wi-Fi e o login configurados pelo celular e o visual definido. Falta testá-lo na placa. O restante do que está descrito abaixo como firmware é o projeto dele.

## Visão geral

```mermaid
flowchart TD
    A[Spotify Web API] -->|HTTPS: música atual e progresso| C[ESP32-S3]
    B[LRCLIB] -->|HTTPS: letra| C
    C --> D[Tela 3,5 pol. integrada]
    E[Celular] -->|login pelo QR code| F[Página HTTPS estática]
    F -->|repassa o código temporário| C
```

## Decisões

| # | Ponto | Decisão | Motivo |
| --- | --- | --- | --- |
| 1 | Arquitetura | Só ESP32, direto no formato final | Elimina a segunda placa, a segunda fonte e o cartão SD |
| 2 | Placa | Waveshare ESP32-S3-Touch-LCD-3.5: PSRAM e tela de 3,5" (480×320) integrada | Memória para HTTPS, letra e tela; sem jumpers |
| 3 | Login | QR code + página HTTPS estática | O Spotify só aceita callback HTTPS ou loopback |
| 4 | Token | NVS simples agora; avaliar criptografia no fim | Resiste a queda de energia e é fácil de depurar |
| 5 | Título | Buscar o original; se falhar, o limpo (só palavras inteiras), conferindo a duração | Evita cortes como "Song - Olive Tree" → "Song" |
| 6 | Letras | Só LRCLIB; sem sincronia, texto rolando com aviso | Scraping de HTML é frágil e pesado no ESP32 |
| 7 | Consultas | Duas tarefas FreeRTOS, ritmo variável | A tela não trava e o limite da API é respeitado |
| 8 | Tela | Máquina de estados | Evita mensagens presas, como "Buscando letra..." |

## Firmware

### Tarefa de rede

- Consulta `/v1/me/player/currently-playing`: a cada 3 s tocando ou no primeiro minuto de pausa, a cada 10 s depois disso, e logo após o fim previsto da música.
- Em erro 429, espera o tempo indicado em `Retry-After`.
- Quando a música muda, busca a letra completa no LRCLIB e a guarda em memória. Ao terminar a busca, consulta o Spotify de novo na hora, pois a faixa pode ter mudado.
- Renova o access token antes de expirar. Se vier um refresh token novo, ele substitui o antigo na NVS.

### Tarefa de tela

- Calcula a linha atual pelo relógio local, a partir do último `progress_ms` recebido. Não depende da rede para avançar.
- Redesenha quando muda o estado, a música ou a linha.
- Usa fonte própria com acentos (ç, ã, é...), pois as fontes padrão não os incluem.

### Visual

| Ponto | Decisão |
| --- | --- |
| Disposição | Verso atual grande, à esquerda; o anterior e o próximo menores e apagados |
| Fundo | Liso, na cor dominante da capa, escurecida até o branco ter contraste de 6:1; `#191414` enquanto a capa não chega |
| Fonte | Figtree (licença OFL), com a DejaVu para sinais que ela não tem, como ♪ |
| Sem letra | Capa inteira à esquerda, título e artista à direita, sem QR code |
| Troca de verso | O texto desliza para cima em 0,3 s, começando 0,15 s antes da hora |
| Rodapé | Música, artista, logo do Spotify, tempo e barra de progresso |

A capa é baixada depois da letra, que tem prioridade, e reaproveitada entre músicas do mesmo álbum. Só JPEG comum é aceito; se vier no formato progressivo, a tela fica sem a imagem.

Sem o QR code, a tela da capa não traz o link para a música que as diretrizes do Spotify pedem.

### Estados da tela

```mermaid
stateDiagram-v2
    [*] --> Portal: sem rede salva
    [*] --> SemWifi: com rede salva
    Portal --> SemWifi: salvou e reiniciou
    SemWifi --> Portal: 1 min sem conseguir conectar
    SemWifi --> Login: conectou, sem token válido
    SemWifi --> Parado: conectou, com token
    Login --> Parado: autorizado
    Parado --> Buscando: música nova
    Buscando --> Letra: sincronizada
    Buscando --> SemSincronia: só texto simples
    Buscando --> SemLetra: não achou ou instrumental
    Letra --> Pausado: pausou
    Pausado --> Letra: voltou a tocar
    Letra --> Buscando: música nova
    SemSincronia --> Buscando: música nova
    SemLetra --> Buscando: música nova
    Letra --> Parado: nada tocando
```

Além das transições do diagrama:

- `Pausado` também vale para `SemSincronia` e `SemLetra`, voltando ao estado de origem.
- Nada tocando leva a `Parado` a partir de qualquer estado de música.
- Segurar o botão BOOT por 3 s leva a `Portal` a partir de qualquer estado.
- Token recusado (`invalid_grant`) leva a `Login`; perder o Wi-Fi leva a `SemWifi`, e outras falhas levam a um estado de erro, com novas tentativas cada vez mais espaçadas. Nos dois casos, uma música em andamento continua na tela até o fim, pelo relógio local.

### Login

1. O ESP32 mostra um QR code com o próprio endereço na rede (`http://192.168.x.x/`). O endereço de autorização do Spotify tem mais de 300 caracteres e daria um código denso demais para a tela.
2. O celular, na mesma rede Wi-Fi, abre esse endereço. O ESP32 gera o par PKCE e o `state` e encaminha ao Spotify, que, depois de autorizado, redireciona para a página HTTPS estática ([docs/index.html](docs/index.html)).
3. A página repassa `code` e `state` ao endereço local do ESP32 (que vai embutido no `state`), no fragmento da URL. Ela aceita só endereços de rede privada, para não servir de redirecionador aberto.
4. O ESP32 confere o `state` e troca o código pelos tokens. O `code_verifier` nunca sai do aparelho, então o código sozinho não serve a terceiros.

O refresh token [vence 6 meses após a autorização](https://developer.spotify.com/blog/2026-06-18-refresh-token-expiration), e renovar o access token não estende o prazo. O estado `Login` faz parte do uso normal.

### Configuração do Wi-Fi

Sem rede salva, ou com o botão BOOT, o aparelho cria uma rede própria protegida por senha, sorteada a cada vez e mostrada na tela com um QR code. Um DNS local leva qualquer endereço ao formulário, que pede a rede, a senha e o Client ID.

Se a rede salva não conectar em 1 minuto depois de ligar, o portal abre sozinho. Nesse caso, sem ninguém nele por 3 minutos, o aparelho reinicia e tenta a rede de novo, pois o roteador pode só ter demorado a voltar.

## Protótipo em Python

| Arquivo | Papel |
| --- | --- |
| `spotify_auth.py` | Login pelo PC (PKCE) |
| `spotify_client.py` | Tokens e música atual |
| `lyrics.py` | Busca no LRCLIB, leitura de LRC e fallback |
| `letras_scraper.py` | Scraping do letras.com.br; **não será levado ao firmware** |
| `server.py` | Endpoint `/now` e simulador da tela em `http://localhost:5000` |
| `karaoke_demo.py` | Demonstração no terminal |

Para rodar:

1. Crie um app no [Spotify Developer Dashboard](https://developer.spotify.com/dashboard) com a Redirect URI `http://127.0.0.1:8888/callback`.
2. Defina a variável de ambiente `SPOTIFY_CLIENT_ID` com o Client ID do app. No Windows: `setx SPOTIFY_CLIENT_ID "seu_client_id"` e abra um novo terminal. No Linux ou macOS: `export SPOTIFY_CLIENT_ID="seu_client_id"`.
3. Execute `pip install -r requirements.txt`, `python spotify_auth.py` (uma vez) e `python server.py`.

Problemas conhecidos, que o firmware não deve herdar:

- `line_id` não muda quando a busca termina sem resultado, e o simulador fica em "Buscando letra...".
- `clean_title` casa trechos dentro de palavras ("live" em "Olive").
- Sem versão de duração compatível, a pesquisa pode usar a sincronia de outra versão da música, e a letra sai fora do tempo.
- A espera após o erro 429 ignora `Retry-After`.
- A busca da letra bloqueia a consulta ao Spotify.
- `tokens.json` é sobrescrito direto e pode se corromper numa queda de energia.
- `harmonauta-lyrics-api` é um submódulo sem `.gitmodules`; nada depende dele.

## Plano de desenvolvimento

1. [ ] Tela: desenhar um texto fixo próprio, com acentos e quebra de linha (código pronto; falta testar na placa)
2. [ ] Wi-Fi e LRCLIB: buscar e sincronizar uma música escolhida no código (código pronto; falta testar na placa)
3. [ ] Spotify: música atual, com renovação do token; guardar também o endereço da capa do álbum (código pronto; falta testar na placa)
4. [ ] Login por QR code e portal de configuração do Wi-Fi (código pronto; falta testar na placa e publicar a página)
5. [ ] Design: aparência das letras, fundo liso no estilo do app do Spotify e capa do álbum quando não houver letra (código pronto; falta testar na placa)
6. [ ] Bateria e caixa
7. [ ] Criptografia da NVS

## Restrições externas

- **Spotify, acesso:** o nível [Personal](https://developer.spotify.com/personal/documentation/web-api/concepts/access-tiers) (antigo modo de desenvolvimento) é para uso pessoal e não comercial, com até 5 usuários além do dono do app. O dono [precisa ter conta Premium](https://developer.spotify.com/blog/2026-02-06-update-on-developer-access-and-platform-security).
- **Spotify, letras:** a [política](https://developer.spotify.com/policy) proíbe integrar o conteúdo com letras de outro serviço, e as [orientações de conformidade](https://developer.spotify.com/policy/complying/) citam a sincronização com letras. Os novos termos [valem para apps existentes a partir de 7 de janeiro de 2027](https://developer.spotify.com/blog/2026-12-08-updates-to-spotify-for-developers).
- **Letras:** são obras protegidas por direito autoral. O repositório não deve incluir letras, nem como exemplo.
- **Spotify, capa do álbum:** as [diretrizes de design](https://developer.spotify.com/documentation/design) pedem a capa inteira, sem corte, desfoque nem texto por cima, e acompanhada do logo do Spotify e de um link para a música.
- **Wi-Fi:** o ESP32-S3 só usa redes de 2,4 GHz.
