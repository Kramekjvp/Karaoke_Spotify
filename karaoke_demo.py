"""Karaokê no terminal: mostra a linha atual da letra da música tocando no Spotify.

    python karaoke_demo.py

Pré-requisito: já ter rodado spotify_auth.py (tokens.json existente).
"""
import logging
import time

import requests

from lyrics import get_lyrics
from spotify_client import AuthError, get_now_playing

POLL_S = 3  # intervalo entre consultas ao Spotify
SYNC_OFFSET_MS = 0  # ajuste fino: positivo = letra adianta, negativo = atrasa
WINDOW = 2  # linhas mostradas antes/depois da atual

BOLD, DIM, RESET = "\033[1m", "\033[2m", "\033[0m"


def render(track, lyr, idx):
    print("\033[2J\033[H", end="")  # limpa a tela
    print(f"♪ {', '.join(track['artists'])} — {track['name']}")
    print(f"{DIM}fonte: {lyr.source} | sincronizada: {lyr.synced}{RESET}\n")
    lo, hi = max(0, idx - WINDOW), min(len(lyr.lines), idx + WINDOW + 1)
    for i in range(lo, hi):
        text = lyr.lines[i][1] or "♪"
        if i == idx:
            print(f"{BOLD}> {text}{RESET}")
        else:
            print(f"{DIM}  {text}{RESET}")


def main():
    logging.basicConfig(level=logging.WARNING, format="%(levelname)s %(message)s")
    print("Aguardando música... (Ctrl+C para sair)")

    np, lyr, track_id, last_idx = None, None, None, object()
    next_poll = 0.0

    try:
        while True:
            now = time.time()

            if now >= next_poll:
                next_poll = now + POLL_S
                try:
                    np = get_now_playing()
                except (RuntimeError, requests.RequestException) as exc:
                    print("Erro ao consultar o Spotify:", exc)
                    np = None
                except AuthError as exc:
                    raise SystemExit(f"{exc}")

                new_id = np["track_id"] if np else None
                if new_id != track_id:
                    track_id, lyr, last_idx = new_id, None, object()
                    if np:
                        print(f"Buscando letra de '{np['name']}'...")
                        lyr = get_lyrics(np)
                        if lyr is None:
                            print("Nenhuma letra encontrada para esta música.")
                        elif lyr.instrumental:
                            print("Faixa instrumental.")
                            lyr = None

            if np and lyr:
                progress = np["progress_ms"] + SYNC_OFFSET_MS
                if np["is_playing"]:  # extrapola entre uma consulta e outra
                    progress += (now - np["fetched_at"]) * 1000
                idx = lyr.index_at(progress)
                if idx != last_idx:
                    last_idx = idx
                    if idx >= 0:
                        render(np, lyr, idx)

            time.sleep(0.1)
    except KeyboardInterrupt:
        print("\nAté mais!")


if __name__ == "__main__":
    main()