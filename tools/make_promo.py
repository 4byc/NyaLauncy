#!/usr/bin/env python3
"""Draws social media images for NyaLauncy (1600x900, 16:9), in English and
Indonesian, from the screenshots in docs/screenshots. Standard library only.

  docs/promo/promo-en.png
  docs/promo/promo-id.png

Run from the project root:  python3 tools/make_promo.py
"""
import os
import struct
import sys
import zlib

sys.path.insert(0, os.path.dirname(__file__))
from make_art import (Image, CAT, CAT_COLORS, BG, BG2, LINE, TEXT, PINK, BLUE,
                      draw_sprite, lerp)

DIM = (0xA0, 0x90, 0xA0)

FONT = {  # 5x7
    " ": ["00000"] * 7,
    "a": ["00000", "00000", "01110", "00001", "01111", "10001", "01111"],
    "b": ["10000", "10000", "10110", "11001", "10001", "10001", "11110"],
    "c": ["00000", "00000", "01110", "10000", "10000", "10001", "01110"],
    "d": ["00001", "00001", "01101", "10011", "10001", "10001", "01111"],
    "e": ["00000", "00000", "01110", "10001", "11111", "10000", "01110"],
    "f": ["00110", "01001", "01000", "11100", "01000", "01000", "01000"],
    "g": ["00000", "01111", "10001", "10001", "01111", "00001", "01110"],
    "h": ["10000", "10000", "10110", "11001", "10001", "10001", "10001"],
    "i": ["00100", "00000", "01100", "00100", "00100", "00100", "01110"],
    "k": ["10000", "10000", "10010", "10100", "11000", "10100", "10010"],
    "l": ["01100", "00100", "00100", "00100", "00100", "00100", "01110"],
    "m": ["00000", "00000", "11010", "10101", "10101", "10001", "10001"],
    "n": ["00000", "00000", "10110", "11001", "10001", "10001", "10001"],
    "o": ["00000", "00000", "01110", "10001", "10001", "10001", "01110"],
    "p": ["00000", "00000", "11110", "10001", "11110", "10000", "10000"],
    "r": ["00000", "00000", "10110", "11001", "10000", "10000", "10000"],
    "s": ["00000", "00000", "01110", "10000", "01110", "00001", "11110"],
    "t": ["01000", "01000", "11100", "01000", "01000", "01001", "00110"],
    "u": ["00000", "00000", "10001", "10001", "10001", "10011", "01101"],
    "w": ["00000", "00000", "10001", "10001", "10101", "10101", "01010"],
    "y": ["00000", "00000", "10001", "10001", "01111", "00001", "01110"],
    "A": ["01110", "10001", "10001", "11111", "10001", "10001", "10001"],
    "C": ["01110", "10001", "10000", "10000", "10000", "10001", "01110"],
    "F": ["11111", "10000", "10000", "11110", "10000", "10000", "10000"],
    "G": ["01110", "10001", "10000", "10111", "10001", "10001", "01111"],
    "K": ["10001", "10010", "10100", "11000", "10100", "10010", "10001"],
    "L": ["10000", "10000", "10000", "10000", "10000", "10000", "11111"],
    "N": ["10001", "11001", "10101", "10011", "10001", "10001", "10001"],
    "P": ["11110", "10001", "10001", "11110", "10000", "10000", "10000"],
    "R": ["11110", "10001", "10001", "11110", "10100", "10010", "10001"],
    "S": ["01111", "10000", "10000", "01110", "00001", "00001", "11110"],
    "4": ["00010", "00110", "01010", "10010", "11111", "00010", "00010"],
    "5": ["11111", "10000", "11110", "00001", "00001", "10001", "01110"],
    "&": ["01100", "10010", "10100", "01000", "10101", "10010", "01101"],
    ".": ["00000", "00000", "00000", "00000", "00000", "01100", "01100"],
    "/": ["00001", "00010", "00010", "00100", "01000", "01000", "10000"],
    "-": ["00000", "00000", "00000", "11111", "00000", "00000", "00000"],
    "*": ["00000", "00100", "10101", "01110", "10101", "00100", "00000"],
}

TEXTS = {
    "en": {
        "tag": ["Compact launcher", "for PSP Go"],
        "points": ["Games & homebrew", "Plugins & files", "Sounds & Nya"],
        "shot": "main-menu.png",
        "foot": "Free & open source - ARK-4/ARK-5",
    },
    "id": {
        "tag": ["Launcher ringkas", "untuk PSP Go"],
        "points": ["Game & homebrew", "Plugin & file", "Suara & Nya"],
        "shot": "main-menu-id.png",
        "foot": "Gratis & open source - ARK-4/ARK-5",
    },
}
URL = "github.com/4byc/NyaLauncy"


def text(img, s, x, y, scale, color):
    for ch in s:
        glyph = FONT[ch]
        for r, row in enumerate(glyph):
            for c, bit in enumerate(row):
                if bit == "1":
                    img.rect(x + c * scale, y + r * scale, scale, scale, color)
        x += 6 * scale
    return x


def load_png(path):
    """Reads the plain RGB PNGs our tools write (filter 0 on every row)."""
    data = open(path, "rb").read()
    pos, idat, w, h = 8, b"", 0, 0
    while pos < len(data):
        n = struct.unpack(">I", data[pos:pos + 4])[0]
        tag, body = data[pos + 4:pos + 8], data[pos + 8:pos + 8 + n]
        if tag == b"IHDR":
            w, h = struct.unpack(">II", body[:8])
        elif tag == b"IDAT":
            idat += body
        pos += 12 + n
    raw = zlib.decompress(idat)
    stride = 1 + w * 3
    return w, h, [[tuple(raw[y * stride + 1 + x * 3: y * stride + 4 + x * 3])
                   for x in range(w)] for y in range(h)]


def paste(img, shot, x0, y0, scale):
    w, h, px = shot
    for y in range(h):
        for x in range(w):
            img.rect(x0 + x * scale, y0 + y * scale, scale, scale, px[y][x])


def make(lang):
    t = TEXTS[lang]
    W, H = 1600, 900
    img = Image(W, H)
    for y in range(H):
        row = lerp(BG2, BG, y / (H - 1))
        for x in range(W):
            img.set(x, y, row)
    for y in range(0, H, 12):                       # faint grid
        for x in range(0, W, 3):
            img.set(x, y, lerp(img.px[y * W + x][:3], LINE, 0.25))
    for (x, y) in [(80, 60), (420, 120), (520, 820), (60, 760), (1520, 70), (1180, 40)]:
        for d in range(-3, 4):
            img.set(x + d, y, LINE)
            img.set(x, y + d, LINE)
        img.rect(x - 1, y - 1, 2, 2, BLUE)

    # left column: Nya, name, tagline, three points
    x = 72
    draw_sprite(img, CAT, CAT_COLORS, x, 96, 8)
    nx = text(img, "Nya", x, 250, 8, PINK)
    text(img, "Launcy", nx, 250, 8, TEXT)
    for i, line in enumerate(t["tag"]):
        text(img, line, x, 340 + i * 40, 4, TEXT)
    for i, line in enumerate(t["points"]):
        text(img, "*", x, 470 + i * 44, 4, PINK)
        text(img, line, x + 36, 470 + i * 44, 4, DIM)

    # right: the real screenshot at 2x in a pink frame
    shot = load_png(os.path.join("docs", "screenshots", t["shot"]))
    sx, sy = W - 960 - 64, 120
    img.rect(sx - 8, sy - 8, 960 + 16, 544 + 16, PINK)
    img.rect(sx - 4, sy - 4, 960 + 8, 544 + 8, BG)
    paste(img, shot, sx, sy, 2)

    # footer: license line and where to get it
    text(img, t["foot"], sx, 720, 3, DIM)
    text(img, URL, sx, 770, 4, BLUE)
    return img


if __name__ == "__main__":
    os.makedirs(os.path.join("docs", "promo"), exist_ok=True)
    for lang in TEXTS:
        out = os.path.join("docs", "promo", "promo-%s.png" % lang)
        make(lang).save(out)
        print("wrote", out)
