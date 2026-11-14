"""Scraper do letras.com.br, extraído do app.py (sem Flask nem cache).

letras.com bloqueia scraping (403); letras.com.br responde normalmente.
"""
import re
import unicodedata
from difflib import SequenceMatcher

import requests
from bs4 import BeautifulSoup

USER_AGENT = (
    "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
    "(KHTML, like Gecko) Chrome/91.0.4472.124 Safari/537.36"
)
TIMEOUT = (3.05, 27)  # (connect, read)
MIN_SCORE = 0.6  # similaridade mínima entre o título pedido e o slug da música
NON_SONG_SLUGS = {"discografia", "biografia", "curiosidades", "contribuicao", "traducao"}

_session = None


def _get_session() -> requests.Session:
    global _session
    if _session is None:
        _session = requests.Session()
        _session.headers.update(
            {"User-Agent": USER_AGENT, "Accept-Language": "pt-BR"}
        )
    return _session


def sanitize_slug(text: str) -> str:
    """'Guns N' Roses' -> 'guns-n-roses'; 'Águas de Março' -> 'aguas-de-marco'."""
    text = text.strip().lower().replace("'", "").replace("’", "")
    text = unicodedata.normalize("NFKD", text)
    text = "".join(c for c in text if not unicodedata.combining(c))
    return re.sub(r"[^a-z0-9]+", "-", text).strip("-")


def clean_lyrics(text: str) -> str:
    text = re.sub(r"\n{3,}", "\n\n", text)
    text = re.sub(r"^\s+", "", text)
    text = re.sub(r"<[^>]+>", "", text)
    return text.strip()


def fetch_letras(artist: str, title: str):
    """Busca a letra no letras.com.br.

    Retorna {'lyrics', 'title', 'score', 'url'} ou None se não achar.
    Erros de rede (requests.RequestException) sobem para o chamador.
    """
    session = _get_session()
    artist_slug = sanitize_slug(artist)

    resp = session.get(f"https://www.letras.com.br/{artist_slug}/", timeout=TIMEOUT)
    if resp.status_code != 200:
        return None

    # As músicas aparecem como <a href="https://www.letras.com.br/{artista}/{slug}">
    soup = BeautifulSoup(resp.text, "html.parser")
    pattern = re.compile(
        rf"^https://www\.letras\.com\.br/{re.escape(artist_slug)}/([a-z0-9-]+)$"
    )
    song_slugs = set()
    for link in soup.find_all("a", href=True):
        href = link["href"].split("#")[0].rstrip("/")
        m = pattern.match(href)
        if m and m.group(1) not in NON_SONG_SLUGS:
            song_slugs.add(m.group(1))
    if not song_slugs:
        return None

    title_slug = sanitize_slug(title)
    best_slug, best_score = None, 0.0
    for slug in song_slugs:
        score = SequenceMatcher(None, title_slug, slug).ratio()
        if score > best_score:
            best_slug, best_score = slug, score
    if not best_slug or best_score < MIN_SCORE:
        return None

    url = f"https://www.letras.com.br/{artist_slug}/{best_slug}"
    lyrics_resp = session.get(url, timeout=TIMEOUT)
    if lyrics_resp.status_code != 200:
        return None

    section = BeautifulSoup(lyrics_resp.text, "html.parser").find(
        "section", class_="lyrics-section"
    )
    if not section:
        return None
    for br in section.find_all("br"):
        br.replace_with("\n")
    lyrics = clean_lyrics(section.get_text())
    if not lyrics:
        return None

    return {
        "lyrics": lyrics,
        "title": best_slug.replace("-", " ").title(),
        "score": round(best_score, 2),
        "url": url,
    }