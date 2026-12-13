#!/usr/bin/env python3
"""Draws the social media image for NyaLauncy (1600x900, 16:9, English)
from the screenshots in docs/screenshots. Standard library only.

  docs/promo/promo-en.png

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
    "v": ["00000", "00000", "10001", "10001", "10001", "01010", "00100"],
    "z": ["00000", "00000", "11111", "00010", "00100", "01000", "11111"],
    "x": ["00000", "00000", "10001", "01010", "00100", "01010", "10001"],
    "M": ["10001", "11011", "10101", "10101", "10001", "10001", "10001"],
    "U": ["10001", "10001", "10001", "10001", "10001", "10001", "01110"],
    "B": ["11110", "10001", "10001", "11110", "10001", "10001", "11110"],
    "0": ["01110", "10001", "10011", "10101", "11001", "10001", "01110"],
    "1": ["00100", "01100", "00100", "00100", "00100", "00100", "01110"],
    ",": ["00000", "00000", "00000", "00000", "01100", "00100", "01000"],
}

TEXT_EN = {
    "tag": ["Cozy launcher", "for PSP Go"],
    "points": ["Music on a spinning vinyl", "4 themes, 4 Nyas", "Games, homebrew & files", "USB without stopping"],
    "foot": "Free & open source - for ARK custom firmware",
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
    """Reads an 8-bit RGB or RGBA PNG (any row filter) into rows of RGB."""
    data = open(path, "rb").read()
    pos, idat, w, h, ctype = 8, b"", 0, 0, 2
    while pos < len(data):
        n = struct.unpack(">I", data[pos:pos + 4])[0]
        tag, body = data[pos + 4:pos + 8], data[pos + 8:pos + 8 + n]
        if tag == b"IHDR":
            w, h = struct.unpack(">II", body[:8])
            ctype = body[9]
        elif tag == b"IDAT":
            idat += body
        pos += 12 + n
    bpp = 4 if ctype == 6 else 3
    raw, stride = zlib.decompress(idat), w * bpp
    prev, rows, i = bytearray(stride), [], 0
    for _ in range(h):
        f, line = raw[i], bytearray(raw[i + 1:i + 1 + stride])
        i += 1 + stride
        for x in range(stride):
            a = line[x - bpp] if x >= bpp else 0
            b = prev[x]
            c = prev[x - bpp] if x >= bpp else 0
            if f == 1: line[x] = (line[x] + a) & 255
            elif f == 2: line[x] = (line[x] + b) & 255
            elif f == 3: line[x] = (line[x] + (a + b) // 2) & 255
            elif f == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append([tuple(line[x * bpp:x * bpp + 3]) for x in range(w)])
        prev = line
    return w, h, rows


def paste(img, shot, x0, y0, scale):
    w, h, px = shot
    for y in range(h):
        for x in range(w):
            img.rect(x0 + x * scale, y0 + y * scale, scale, scale, px[y][x])


def frame(img, x, y, w, h, color, width=4):
    img.rect(x - 2 * width, y - 2 * width, w + 4 * width, h + 4 * width, color)
    img.rect(x - width, y - width, w + 2 * width, h + 2 * width, BG)


def make():
    t = TEXT_EN
    W, H = 1600, 900
    img = Image(W, H)
    for y in range(H):
        row = lerp(BG2, BG, y / (H - 1))
        for x in range(W):
            img.set(x, y, row)
    for y in range(0, H, 12):                       # faint grid
        for x in range(0, W, 3):
            img.set(x, y, lerp(img.px[y * W + x][:3], LINE, 0.25))
    import random
    rnd = random.Random(5)
    for _ in range(90):                             # stars and sakura petals
        x, y = rnd.randrange(W), rnd.randrange(H)
        img.rect(x, y, 3, 3, PINK if rnd.random() < 0.3 else LINE)

    # left column: Nya, name, version, tagline, points
    x = 72
    draw_sprite(img, CAT, CAT_COLORS, x, 80, 8)
    nx = text(img, "Nya", x, 236, 8, PINK)
    nx = text(img, "Launcy", nx, 236, 8, TEXT)
    img.rect(x, 316, 152, 44, PINK)                 # a v1.00 tag
    text(img, "v1.00", x + 14, 324, 4, BG)
    for i, line in enumerate(t["tag"]):
        text(img, line, x, 392 + i * 40, 4, TEXT)
    for i, line in enumerate(t["points"]):
        text(img, "*", x, 500 + i * 40, 3, PINK)
        text(img, line, x + 30, 500 + i * 40, 3, DIM)

    # right: Home at 2x, and Nerd Mode with music in front of its corner
    home = load_png(os.path.join("docs", "screenshots", "home.png"))
    sx, sy = W - 960 - 56, 70
    frame(img, sx, sy, 960, 544, PINK)
    paste(img, home, sx, sy, 2)
    nerd = load_png(os.path.join("docs", "screenshots", "nerd-music.png"))
    nx0, ny0 = W - 480 - 30, sy + 490
    frame(img, nx0, ny0, 480, 272, BLUE)
    paste(img, nerd, nx0, ny0, 1)

    # footer: license line and where to get it
    text(img, t["foot"], x, 720, 3, DIM)
    text(img, URL, x, 770, 4, BLUE)
    return img


if __name__ == "__main__":
    os.makedirs(os.path.join("docs", "promo"), exist_ok=True)
    out = os.path.join("docs", "promo", "promo-en.png")
    make().save(out)
    print("wrote", out)
