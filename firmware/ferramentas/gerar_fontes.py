"""Gera as fontes VLW com acentos usadas pelo firmware (src/fontes.cpp).

    pip install pillow fonttools
    python ferramentas/gerar_fontes.py

Só é preciso rodar de novo para mudar o tamanho, a fonte ou os caracteres.
"""
import struct
from pathlib import Path

from fontTools.ttLib import TTFont
from PIL import ImageFont

RAIZ = Path(__file__).resolve().parent.parent
FONTES = [  # (nome no C++, arquivo, tamanho em px)
    ("FONTE_GRANDE", "Figtree-ExtraBold.ttf", 38),
    ("FONTE_MEDIA", "Figtree-ExtraBold.ttf", 29),
    ("FONTE_VERSO", "Figtree-Bold.ttf", 23),
    ("FONTE_FORTE", "Figtree-SemiBold.ttf", 18),
    ("FONTE_LEVE", "Figtree-Regular.ttf", 18),
]
RESERVA = "DejaVuSans-Bold.ttf"  # para o que a Figtree não tem, como ♪
# ASCII, Latin-1 (português, espanhol, francês...) e sinais comuns em letras.
CODIGOS = sorted({*range(0x20, 0x7F), *range(0xA0, 0x100),
                  *map(ord, "ŒœŸ–—‘’“”•…€♪♫")})


def gerar_vlw(caminho: Path, tamanho: int) -> bytes:
    fonte = ImageFont.truetype(str(caminho), tamanho)
    reserva = ImageFont.truetype(str(caminho.with_name(RESERVA)), round(tamanho * 0.9))
    tem = TTFont(caminho).getBestCmap()
    ascent, descent = fonte.getmetrics()
    cabecalho = struct.pack(">6i", len(CODIGOS), 11, tamanho, 0, ascent, descent)
    tabela, bitmaps = b"", b""
    for codigo in CODIGOS:
        letra = chr(codigo)
        f = fonte if codigo in tem else reserva
        avanco = round(f.getlength(letra))
        x0, y0, x1, y1 = f.getbbox(letra, anchor="ls")  # relativo à linha de base
        w, h = x1 - x0, y1 - y0
        if w <= 0 or h <= 0:  # espaços
            tabela += struct.pack(">7i", codigo, 0, 0, avanco, 0, 0, 0)
            continue
        mascara, desloc = f.getmask2(letra, mode="L", anchor="ls")
        w, h = mascara.size
        tabela += struct.pack(">7i", codigo, h, w, avanco, -desloc[1], desloc[0], 0)
        bitmaps += bytes(mascara)
    return cabecalho + tabela + bitmaps


def main():
    linhas = ["// Gerado por ferramentas/gerar_fontes.py. Não edite à mão.",
              "// Fontes Figtree e DejaVu: licenças em fontes/.", '#include "fontes.hpp"', ""]
    for nome, arquivo, tamanho in FONTES:
        dados = gerar_vlw(RAIZ / "fontes" / arquivo, tamanho)
        linhas.append(f"alignas(4) const uint8_t {nome}[{len(dados)}] = {{")
        linhas += ["".join(f"{b}," for b in dados[i:i + 32])
                   for i in range(0, len(dados), 32)]
        linhas += ["};", ""]
        print(f"{nome}: {len(dados) / 1024:.0f} KB")
    (RAIZ / "src" / "fontes.cpp").write_text("\n".join(linhas), encoding="utf-8")


if __name__ == "__main__":
    main()
