# Arquitetura — Projeto Spotify Letras

Display estilo karaokê: mostra no TFT a letra da música que está tocando no Spotify, sincronizada quando possível.

## Visão geral

```mermaid
flowchart TD
    A[Spotify Web API] -->|OAuth + musica atual| C[Raspberry Pi]
    B[Fontes de letra] -->|Vagalume/Musixmatch + fallback letras.com.br| C
    C -->|HTTP local, JSON| D[ESP32]
    D -->|SPI| E[Display TFT]
```

## Componentes

### 1. Raspberry Pi — backend Python

- OAuth 2.0 com Spotify (Authorization Code + refresh token persistido em disco)
- Polling periódico de `/me/player/currently-playing` (música atual + `progress_ms`)
- Busca de letra:
  - **Primária**: Vagalume/Musixmatch — linha a linha, com timestamp
  - **Fallback**: scraping do letras.com.br (letra completa, sem timestamp) — já testado e funcionando, via `harmonauta-lyrics-api` adaptado
- Calcula qual linha deveria estar na tela agora, com base no `progress_ms`
- Serve um endpoint HTTP local simples (ex.: `GET /now` → `{"linha": "...", "timestamp_ms": ...}`) pro ESP32 consultar

### 2. ESP32 — firmware

- Conecta na mesma rede WiFi local do Raspberry Pi
- Faz polling HTTP a cada \~500ms–1s no endpoint do Raspberry Pi
- Renderiza o texto no TFT (biblioteca `TFT_eSPI`)
- Não lida com TLS, OAuth nem parsing de HTML — só recebe texto pronto

### 3. Display TFT colorido

- Conectado ao ESP32 via SPI
- Modo sincronizado: mostra a linha atual
- Modo fallback (letra sem timestamp): texto corrido com scroll automático

## Protocolo de comunicação Raspberry Pi ↔ ESP32

- **V1** (ponto de partida): HTTP polling simples — mais fácil de implementar e debugar
- **V2** (se sobrar tempo): WebSocket ou MQTT, pra push em vez de polling — sincronismo mais fino

## Decisões já tomadas

| Ponto | Decisão |
| --- | --- |
| Microcontrolador | ESP32 |
| Display | TFT colorido |
| Arquitetura | Dividida — Raspberry Pi (backend) + ESP32 (display) |
| Fonte de letra sincronizada | Vagalume/Musixmatch |
| Fonte de letra fallback | letras.com.br, via `harmonauta-lyrics-api` adaptado (PR em andamento) |
| Protocolo local | HTTP polling (v1) |

## Plano de desenvolvimento sugerido

1. **Backend base** — registrar app no Spotify Developer Dashboard, implementar OAuth + polling de currently-playing, testar via terminal
2. **Letra** — integrar Vagalume/Musixmatch + fallback letras.com.br, expor o endpoint local `/now`
3. **Firmware ESP32** — WiFi + requisição HTTP + parsing do JSON simples
4. **Display** — renderizar texto no TFT, ajustar sincronismo/scroll
5. **Integração e testes** — rodar o sistema completo, testar com músicas variadas (com e sem letra sincronizada)

## Pontos em aberto

- [ ] Registrar app no Spotify Developer Dashboard (client ID/secret)
- [ ] Confirmar acesso à API do Vagalume (token) ou viabilidade do endpoint interno Spotify+Musixmatch
- [ ] Escrever o servidor HTTP local no Raspberry Pi
- [ ] Escrever o firmware do ESP32
- [ ] Abrir o PR no `harmonauta-lyrics-api`
- [ ] Definir layout do texto no TFT (tamanho de fonte, quebra de linha, scroll)