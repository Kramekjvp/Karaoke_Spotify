
"""Configuração do projeto Spotify Letras."""
import os
from pathlib import Path

# Client ID do app criado no Spotify Developer Dashboard.
# Pode vir da variável de ambiente SPOTIFY_CLIENT_ID ou ser colado aqui.
CLIENT_ID = os.environ.get("SPOTIFY_CLIENT_ID", "8055755c8cb241da80759955f642c452")

# Precisa ser IGUAL à Redirect URI cadastrada no Dashboard (caractere por caractere).
REDIRECT_HOST = "127.0.0.1"
REDIRECT_PORT = 8888
REDIRECT_URI = f"http://{REDIRECT_HOST}:{REDIRECT_PORT}/callback"

# Só leitura do que está tocando.
SCOPES = "user-read-currently-playing user-read-playback-state"

# Onde ficam access_token / refresh_token (não versionar no git!).
TOKEN_FILE = Path(__file__).with_name("tokens.json")