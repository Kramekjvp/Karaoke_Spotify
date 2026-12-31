"""Login único no Spotify (Authorization Code + PKCE).

Rode uma vez:
    python spotify_auth.py

Abre o navegador, você autoriza, e os tokens ficam salvos em tokens.json.
Para o gadget, use:
    python spotify_auth.py --esp32

Faz um login separado e grava os dados em firmware/src/secrets.h, sem mexer no
tokens.json: o PC e o ESP32 não devem dividir o mesmo refresh token.

Em máquina sem navegador (ex.: Orange Pi por SSH), use um túnel:
    ssh -L 8888:127.0.0.1:8888 usuario@orangepi
e abra no seu PC a URL que o script imprimir.
"""
import base64
import hashlib
import re
import secrets
import sys
import time
import webbrowser
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlencode, urlparse

import requests

import config
from spotify_client import save_tokens

AUTHORIZE_URL = "https://accounts.spotify.com/authorize"
TOKEN_URL = "https://accounts.spotify.com/api/token"
SECRETS_H = Path(__file__).parent / "firmware" / "src" / "secrets.h"
TIMEOUT_S = 300  # tempo máximo esperando você autorizar


def make_pkce_pair():
    """Gera (code_verifier, code_challenge) conforme RFC 7636 (S256)."""
    verifier = secrets.token_urlsafe(64)  # ~86 caracteres, dentro do limite 43-128
    digest = hashlib.sha256(verifier.encode("ascii")).digest()
    challenge = base64.urlsafe_b64encode(digest).rstrip(b"=").decode("ascii")
    return verifier, challenge


class CallbackHandler(BaseHTTPRequestHandler):
    result: dict = {}

    def do_GET(self):
        url = urlparse(self.path)
        if url.path != "/callback":  # ex.: /favicon.ico
            self.send_response(404)
            self.end_headers()
            return
        CallbackHandler.result = {k: v[0] for k, v in parse_qs(url.query).items()}
        ok = "code" in CallbackHandler.result
        self.send_response(200)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.end_headers()
        msg = (
            "Autorizado! Pode fechar esta aba e voltar ao terminal."
            if ok
            else "Algo deu errado. Veja o terminal."
        )
        self.wfile.write(f"<h2>{msg}</h2>".encode("utf-8"))

    def log_message(self, *args):  # silencia o log do http.server
        pass


def wait_for_callback() -> dict:
    server = HTTPServer((config.REDIRECT_HOST, config.REDIRECT_PORT), CallbackHandler)
    server.timeout = 1
    deadline = time.time() + TIMEOUT_S
    try:
        while not CallbackHandler.result and time.time() < deadline:
            server.handle_request()
    finally:
        server.server_close()
    return CallbackHandler.result


def save_to_firmware(refresh_token: str) -> None:
    """Grava Client ID e refresh token no secrets.h, preservando o resto (Wi-Fi)."""
    example = SECRETS_H.with_name("secrets.exemplo.h")
    source = SECRETS_H if SECRETS_H.exists() else example
    text = source.read_text(encoding="utf-8")
    for name, value in (
        ("SPOTIFY_CLIENT_ID", config.CLIENT_ID),
        ("SPOTIFY_REFRESH_TOKEN", refresh_token),
    ):
        line = f'#define {name} "{value}"'
        text, found = re.subn(rf"^#define {name}\b.*$", lambda _: line, text, flags=re.M)
        if not found:
            text = f"{text.rstrip()}\n{line}\n"
    SECRETS_H.write_text(text, encoding="utf-8")


def main():
    for_esp32 = "--esp32" in sys.argv[1:]
    if not config.CLIENT_ID:
        sys.exit("Defina a variável de ambiente SPOTIFY_CLIENT_ID (veja DOCUMENTACAO.md).")

    verifier, challenge = make_pkce_pair()
    state = secrets.token_urlsafe(16)

    auth_url = AUTHORIZE_URL + "?" + urlencode(
        {
            "response_type": "code",
            "client_id": config.CLIENT_ID,
            "scope": config.SCOPES,
            "redirect_uri": config.REDIRECT_URI,
            "state": state,
            "code_challenge_method": "S256",
            "code_challenge": challenge,
        }
    )

    print("Abrindo o navegador para autorizar. Se não abrir, acesse:\n")
    print(auth_url, "\n")
    webbrowser.open(auth_url)

    result = wait_for_callback()
    if not result:
        sys.exit("Tempo esgotado esperando a autorização.")
    if "error" in result:
        sys.exit(f"Spotify recusou: {result['error']}")
    if result.get("state") != state:
        sys.exit("State não confere (possível callback forjado). Abortando.")

    resp = requests.post(
        TOKEN_URL,
        data={
            "grant_type": "authorization_code",
            "code": result["code"],
            "redirect_uri": config.REDIRECT_URI,
            "client_id": config.CLIENT_ID,
            "code_verifier": verifier,
        },
        timeout=10,
    )
    if resp.status_code != 200:
        sys.exit(f"Falha ao trocar o code por tokens ({resp.status_code}): {resp.text}")

    if for_esp32:
        save_to_firmware(resp.json()["refresh_token"])
        print(f"Pronto! Dados do Spotify gravados em {SECRETS_H}.")
        print("Confira o Wi-Fi nesse arquivo e grave o firmware na placa.")
        return

    save_tokens(resp.json())
    print(f"Pronto! Tokens salvos em {config.TOKEN_FILE.name}.")
    print("Teste com: python spotify_client.py")


if __name__ == "__main__":
    main()