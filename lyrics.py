"""Busca de letras: LRCLIB (sincronizada) com fallback no letras.com.br.

Teste rápido, sem Spotify:
    python lyrics.py "Tom Jobim" "Garota de Ipanema" 176
(o terceiro argumento, duração em segundos, é opcional)
"""
import bisect
import logging
import re
import sys
from dataclasses import dataclass, field

import requests

from letras_scraper import fetch_letras

log = logging.getLogger("lyrics")

LRCLIB_URL = "https://lrclib.net/api"
HEADERS = {"User-Agent": "SpotifyLetras/0.1 (projeto academico de Sistemas Embarcados)"}
DURATION_TOLERANCE_S = 3  # versões com duração muito diferente não sincronizam


# ------------------------------------------------------------ utilidades ----
_NOISE = (
    r"(remaster(ed)?|remasterizad[oa]|mono|stereo|live|ao vivo|version|versão|"
    r"edit|deluxe|bonus|feat\.?|ft\.?|with)"
)


def clean_title(title: str) -> str:
    """Tira sufixos comuns do Spotify: '(feat. X)', '- Remastered 2003', etc."""
    title = re.sub(
        r"\s*[\(\[][^)\]]*" + _NOISE + r"[^)\]]*[\)\]]", "", title, flags=re.I
    )
    title = re.sub(r"\s+-\s+.*" + _NOISE + r".*$", "", title, flags=re.I)
    return title.strip()


_LRC_STAMP = re.compile(r"\[(\d+):(\d{2})(?:[.:](\d{1,3}))?\]")


def parse_lrc(text: str) -> list:
    """'[01:23.45] texto' -> [(83450, 'texto'), ...] ordenado por tempo.

    Linhas com texto vazio são mantidas (pausas instrumentais).
    """
    out = []
    for raw in text.splitlines():
        stamps = list(_LRC_STAMP.finditer(raw))
        if not stamps:
            continue
        content = raw[stamps[-1].end():].strip()
        for m in stamps:
            mm, ss, frac = m.groups()
            ms = int(mm) * 60000 + int(ss) * 1000
            if frac:
                ms += int(frac.ljust(3, "0")[:3])
            out.append((ms, content))
    out.sort(key=lambda x: x[0])
    return out


# ---------------------------------------------------------------- modelo ----
@dataclass
class Lyrics:
    source: str
    synced: bool  # False = tempos estimados uniformemente pela duração
    lines: list = field(default_factory=list)  # [(ms, texto)]
    instrumental: bool = False

    def __post_init__(self):
        self._times = [t for t, _ in self.lines]

    def index_at(self, progress_ms: float) -> int:
        """Índice da linha atual (-1 se ainda não começou)."""
        return bisect.bisect_right(self._times, progress_ms) - 1

    @classmethod
    def from_plain(cls, plain: str, duration_ms: int, source: str) -> "Lyrics":
        texts = [ln.strip() for ln in plain.splitlines() if ln.strip()]
        step = (duration_ms / len(texts)) if duration_ms and texts else 3000
        return cls(source, False, [(int(i * step), t) for i, t in enumerate(texts)])


# ---------------------------------------------------------------- LRCLIB ----
def fetch_lrclib(artist, title, album=None, duration_s=None):
    """Retorna o dict do LRCLIB (syncedLyrics/plainLyrics/instrumental) ou None."""
    params = {"artist_name": artist, "track_name": title}
    if album:
        params["album_name"] = album
    if duration_s:
        params["duration"] = duration_s

    r = requests.get(f"{LRCLIB_URL}/get", params=params, headers=HEADERS, timeout=10)
    if r.status_code == 200:
        return r.json()
    if r.status_code != 404:
        r.raise_for_status()

    # Não achou pela "assinatura" exata: busca aproximada.
    r = requests.get(
        f"{LRCLIB_URL}/search",
        params={"track_name": title, "artist_name": artist},
        headers=HEADERS,
        timeout=10,
    )
    r.raise_for_status()
    results = r.json()

    def diff(x):
        return abs((x.get("duration") or 0) - duration_s) if duration_s else 0

    synced = [
        x for x in results if x.get("syncedLyrics") and diff(x) <= DURATION_TOLERANCE_S
    ]
    if synced:
        return min(synced, key=diff)
    plain = [x for x in results if x.get("plainLyrics")]
    return plain[0] if plain else None


# ----------------------------------------------------------- orquestração ----
def get_lyrics(track: dict):
    """track = dict de spotify_client.get_now_playing(). Retorna Lyrics ou None."""
    title = clean_title(track["name"])
    artist = track["artists"][0]
    duration_ms = track.get("duration_ms") or 0
    duration_s = round(duration_ms / 1000) if duration_ms else None

    lrclib = None
    try:
        lrclib = fetch_lrclib(artist, title, track.get("album"), duration_s)
    except requests.RequestException as exc:
        log.warning("LRCLIB falhou: %s", exc)

    if lrclib and lrclib.get("instrumental"):
        return Lyrics("lrclib", False, [], instrumental=True)
    if lrclib and lrclib.get("syncedLyrics"):
        lines = parse_lrc(lrclib["syncedLyrics"])
        if lines:
            return Lyrics("lrclib", True, lines)

    # Sem versão sincronizada: tenta o letras.com.br (texto estimado pela duração).
    plain, source = None, None
    try:
        found = fetch_letras(artist, title)
        if found:
            plain, source = found["lyrics"], f"letras.com.br ({found['score']})"
    except requests.RequestException as exc:
        log.warning("letras.com.br falhou: %s", exc)

    if not plain and lrclib and lrclib.get("plainLyrics"):
        plain, source = lrclib["plainLyrics"], "lrclib (sem sincronia)"
    if not plain:
        return None
    return Lyrics.from_plain(plain, duration_ms, source)


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO, format="%(levelname)s %(message)s")
    if len(sys.argv) < 3:
        sys.exit('Uso: python lyrics.py "Artista" "Música" [duração_em_segundos]')
    dur_ms = int(float(sys.argv[3]) * 1000) if len(sys.argv) > 3 else 0
    res = get_lyrics(
        {"name": sys.argv[2], "artists": [sys.argv[1]], "duration_ms": dur_ms}
    )
    if res is None:
        sys.exit("Nenhuma letra encontrada.")
    print(f"Fonte: {res.source} | sincronizada: {res.synced} | {len(res.lines)} linhas")
    for ms, text in res.lines[:8]:
        print(f"  {ms // 60000:02d}:{(ms % 60000) / 1000:05.2f}  {text}")