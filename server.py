"""API local para o ESP32: mostra qual linha da letra exibir agora.

    python server.py

Uma thread consulta o Spotify a cada POLL_S segundos e busca a letra quando a
música muda. O ESP32 só chama GET /now (a cada ~500 ms) e desenha o texto.

Endpoints:
    GET /now            -> linha atual (prev/current/next) + estado da reprodução
    GET /now?ascii=1    -> igual, mas sem acentos (plano B p/ fontes sem Latin-1)
    GET /                -> página que atualiza sozinha (simula o display no navegador)
    GET /health         -> {"ok": true}

Pré-requisito: já ter rodado spotify_auth.py (tokens.json existente).
"""
import logging
import os
import threading
import time
import unicodedata

import requests
from flask import Flask, jsonify, request

from lyrics import get_lyrics
from spotify_client import AuthError, get_now_playing

POLL_S = 3  # intervalo entre consultas ao Spotify
SYNC_OFFSET_MS = int(os.environ.get("SYNC_OFFSET_MS", 0))  # + adianta, - atrasa
PORT = int(os.environ.get("PORT", 5000))

log = logging.getLogger("server")
app = Flask(__name__)
# Acentos legíveis no JSON (UTF-8). Flask >= 2.2 usa app.json; versões antigas, config.
if hasattr(app, "json") and hasattr(app.json, "ensure_ascii"):
    app.json.ensure_ascii = False
else:
    app.config["JSON_AS_ASCII"] = False

lock = threading.Lock()
state = {
    "np": None,  # último dict de get_now_playing()
    "track_key": None,
    "lyrics": None,  # objeto Lyrics ou None
    "lyrics_status": None,  # loading | ok | not_found | instrumental
    "error": None,
}


def _set(**kwargs):
    with lock:
        state.update(kwargs)


# ------------------------------------------------- consulta ao Spotify ----
def poll_once() -> float:
    """Uma rodada de consulta. Retorna quantos segundos esperar até a próxima."""
    try:
        np = get_now_playing()
    except AuthError as exc:
        # Ao rodar spotify_auth.py de novo, a próxima rodada se recupera sozinha.
        _set(np=None, track_key=None, lyrics=None, lyrics_status=None,
             error=f"auth: {exc}")
        return 10
    except (RuntimeError, requests.RequestException) as exc:
        _set(error=str(exc))  # mantém o último estado conhecido
        return POLL_S * 2

    if np is None:  # nada tocando
        _set(np=None, track_key=None, lyrics=None, lyrics_status=None, error=None)
        return POLL_S

    key = np["track_id"] or f"{np['name']}|{np['artists']}"  # arquivos locais não têm id
    with lock:
        same_track = state["track_key"] == key
    if same_track:
        _set(np=np, error=None)
        return POLL_S

    # Música nova: publica o estado "loading" e busca a letra.
    _set(np=np, track_key=key, lyrics=None, lyrics_status="loading", error=None)
    try:
        lyr = get_lyrics(np)
    except Exception:  # não deixa a thread morrer por causa de uma letra
        log.exception("Falha ao buscar letra")
        lyr = None

    if lyr is None:
        status = "not_found"
    elif lyr.instrumental:
        status, lyr = "instrumental", None
    else:
        status = "ok"

    with lock:
        if state["track_key"] == key:  # a faixa não mudou durante a busca
            state.update(lyrics=lyr, lyrics_status=status)
    log.info("'%s' -> letra: %s", np["name"], status)
    return POLL_S


def worker():
    while True:
        try:
            wait = poll_once()
        except Exception:
            log.exception("Erro inesperado no loop do Spotify")
            wait = POLL_S * 2
        time.sleep(wait)


# ------------------------------------------------------------- endpoints ----
def to_ascii(text: str) -> str:
    text = text.replace("’", "'").replace("“", '"').replace("”", '"')
    text = unicodedata.normalize("NFKD", text)
    return "".join(c for c in text if not unicodedata.combining(c)).encode(
        "ascii", "ignore"
    ).decode("ascii")


@app.route("/now", methods=["GET"])
def now():
    ascii_mode = request.args.get("ascii") == "1"
    with lock:
        snap = dict(state)

    np, lyr = snap["np"], snap["lyrics"]
    if np is None:
        return jsonify(
            status="error" if snap["error"] else "idle",
            error=snap["error"],
            lyrics_status=None,
            line_id="idle",
            prev="", current="", next="",
        )

    progress = np["progress_ms"]
    if np["is_playing"]:  # extrapola entre uma consulta ao Spotify e outra
        progress += (time.time() - np["fetched_at"]) * 1000
    progress = min(progress, np["duration_ms"] or progress)

    idx, total, prev, cur, nxt = -1, 0, "", "", ""
    if lyr is not None:
        idx = lyr.index_at(progress + SYNC_OFFSET_MS)
        total = len(lyr.lines)

        def line(i):
            return lyr.lines[i][1] if 0 <= i < total else ""

        prev, cur, nxt = line(idx - 1), line(idx), line(idx + 1)

    conv = to_ascii if ascii_mode else (lambda s: s)
    return jsonify(
        status="playing" if np["is_playing"] else "paused",
        error=snap["error"],
        lyrics_status=snap["lyrics_status"],
        track_id=np["track_id"],
        title=conv(np["name"]),
        artist=conv(", ".join(np["artists"])),
        progress_ms=int(progress),
        duration_ms=np["duration_ms"],
        source=lyr.source if lyr else None,
        synced=lyr.synced if lyr else None,
        index=idx,
        total=total,
        # Muda a cada linha nova: o ESP32 só redesenha quando o line_id muda.
        line_id=f"{snap['track_key']}:{idx}",
        prev=conv(prev),
        current=conv(cur),  # "" = pausa instrumental (mostre ♪ ou deixe vazio)
        next=conv(nxt),
    )


INDEX_HTML = """<!doctype html>
<html lang="pt-BR"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Spotify Letras</title>
<style>
 body{margin:0;background:#111;color:#eee;font-family:system-ui,sans-serif;display:flex;
  flex-direction:column;align-items:center;justify-content:center;min-height:100vh;
  text-align:center;padding:1rem;box-sizing:border-box}
 #meta{opacity:.6;margin-bottom:2rem}
 .l{margin:.6rem 0;min-height:1.4em}
 #prev,#next{opacity:.4;font-size:1.2rem}
 #cur{font-size:2rem;font-weight:700;color:#1db954}
 #st{position:fixed;bottom:.5rem;font-size:.8rem;opacity:.5}
</style></head><body>
<div id="meta">&mdash;</div>
<div class="l" id="prev"></div><div class="l" id="cur"></div><div class="l" id="next"></div>
<div id="st"></div>
<script>
const $ = id => document.getElementById(id);
const MSG = {loading: 'Buscando letra...', not_found: 'Letra não encontrada',
             instrumental: 'Instrumental'};
let lastId = null;
async function tick() {
  try {
    const d = await (await fetch('/now')).json();
    $('meta').textContent = d.title ? d.title + ' — ' + d.artist : 'Nada tocando';
    if (d.line_id !== lastId) {  // só redesenha quando a linha muda (igual ao ESP32)
      lastId = d.line_id;
      $('prev').textContent = d.prev;
      $('next').textContent = d.next;
      $('cur').textContent = d.current || MSG[d.lyrics_status] ||
                             (d.lyrics_status === 'ok' ? '♪' : '');
    }
    $('st').textContent = [d.status, d.lyrics_status, d.source,
      d.synced === null ? '' : (d.synced ? 'sincronizada' : 'estimada'),
      d.progress_ms != null ? Math.round(d.progress_ms / 1000) + 's' : '',
      d.error || ''].filter(Boolean).join(' | ');
  } catch (e) { $('st').textContent = 'sem conexão com o servidor'; }
}
tick(); setInterval(tick, 500);
</script></body></html>"""


@app.route("/", methods=["GET"])
def index():
    """Simulador do display no navegador: atualiza sozinho a cada 500 ms."""
    return INDEX_HTML


@app.route("/health", methods=["GET"])
def health():
    return jsonify(ok=True)


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO, format="%(asctime)s %(levelname)s %(message)s")
    threading.Thread(target=worker, daemon=True).start()
    print(f"Servidor em http://0.0.0.0:{PORT}/now  (ESP32: use o IP deste computador)")
    # debug/reloader desligados: o reloader iniciaria a thread do Spotify duas vezes.
    app.run(host="0.0.0.0", port=PORT, debug=False, use_reloader=False)