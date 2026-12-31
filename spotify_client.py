"""Cliente mínimo da Web API do Spotify: gerencia tokens e lê a música atual.

Uso rápido (depois de rodar spotify_auth.py uma vez):
    python spotify_client.py
"""
import json
import os
import time

import requests

import config

TOKEN_URL = "https://accounts.spotify.com/api/token"
NOW_PLAYING_URL = "https://api.spotify.com/v1/me/player/currently-playing"


class AuthError(Exception):
    """Refresh token inválido/ausente: é preciso rodar spotify_auth.py de novo."""


# ---------------------------------------------------------------- tokens ----
def save_tokens(data: dict) -> dict:
    """Salva a resposta do endpoint /api/token em tokens.json."""
    old = load_tokens() or {}
    tokens = {
        "access_token": data["access_token"],
        # Em refresh, o Spotify pode não devolver um refresh_token novo: mantém o antigo.
        "refresh_token": data.get("refresh_token") or old.get("refresh_token"),
        "expires_at": time.time() + int(data.get("expires_in", 3600)) - 30,
        "scope": data.get("scope", old.get("scope", "")),
    }
    config.TOKEN_FILE.write_text(json.dumps(tokens, indent=2))
    try:
        os.chmod(config.TOKEN_FILE, 0o600)  # só o dono lê (ignorado no Windows)
    except OSError:
        pass
    return tokens


def load_tokens():
    if not config.TOKEN_FILE.exists():
        return None
    return json.loads(config.TOKEN_FILE.read_text())


def refresh_access_token(refresh_token: str) -> dict:
    if not config.CLIENT_ID:
        raise AuthError("Defina a variável de ambiente SPOTIFY_CLIENT_ID.")
    resp = requests.post(
        TOKEN_URL,
        data={
            "grant_type": "refresh_token",
            "refresh_token": refresh_token,
            "client_id": config.CLIENT_ID,
        },
        timeout=10,
    )
    if resp.status_code in (400, 401):
        raise AuthError(f"Refresh recusado ({resp.status_code}): {resp.text}")
    resp.raise_for_status()
    return save_tokens(resp.json())


def get_access_token(force_refresh: bool = False) -> str:
    """Devolve um access_token válido, renovando se estiver perto de expirar."""
    tokens = load_tokens()
    if not tokens or not tokens.get("refresh_token"):
        raise AuthError("tokens.json não encontrado. Rode: python spotify_auth.py")
    if force_refresh or time.time() >= tokens["expires_at"]:
        tokens = refresh_access_token(tokens["refresh_token"])
    return tokens["access_token"]


# ----------------------------------------------------------- now playing ----
def get_now_playing(_retry: bool = True):
    """Retorna um dict com a faixa atual, ou None se nada estiver tocando.

    Campos: track_id, name, artists, album, progress_ms, duration_ms,
            is_playing, fetched_at (time.time() local, para extrapolar o progresso).
    Levanta RuntimeError com o status em caso de erro da API (ex.: 403, 429).
    """
    resp = requests.get(
        NOW_PLAYING_URL,
        headers={"Authorization": f"Bearer {get_access_token()}"},
        timeout=10,
    )
    fetched_at = time.time()

    if resp.status_code == 204:  # nada tocando / sem dispositivo ativo
        return None
    if resp.status_code == 401 and _retry:
        get_access_token(force_refresh=True)
        return get_now_playing(_retry=False)
    if resp.status_code == 429:
        wait = resp.headers.get("Retry-After", "?")
        raise RuntimeError(f"429 rate limit — aguarde {wait}s")
    if resp.status_code != 200:
        raise RuntimeError(f"HTTP {resp.status_code}: {resp.text[:300]}")

    data = resp.json()
    item = data.get("item")
    if not item:  # anúncio, podcast sem metadados etc.
        return None
    return {
        "track_id": item.get("id"),
        "name": item.get("name"),
        "artists": [a["name"] for a in item.get("artists", [])],
        "album": (item.get("album") or {}).get("name"),
        "progress_ms": data.get("progress_ms", 0),
        "duration_ms": item.get("duration_ms", 0),
        "is_playing": data.get("is_playing", False),
        "fetched_at": fetched_at,
    }


if __name__ == "__main__":
    print("Consultando o Spotify a cada 3s (Ctrl+C para sair)...")
    try:
        while True:
            try:
                np = get_now_playing()
            except (RuntimeError, AuthError, requests.RequestException) as exc:
                print("Erro:", exc)
            else:
                if np is None:
                    print("Nada tocando.")
                else:
                    estado = "▶" if np["is_playing"] else "⏸"
                    print(
                        f"{estado} {', '.join(np['artists'])} — {np['name']} "
                        f"[{np['progress_ms'] // 1000}s / {np['duration_ms'] // 1000}s]"
                    )
            time.sleep(3)
    except KeyboardInterrupt:
        pass