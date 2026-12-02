#!/usr/bin/env python3
"""Draws NyaLauncy's XMB art as pixel art, using only the standard library.

  assets/ICON0.PNG  144x80   icon shown in the XMB game list
  assets/PIC1.PNG   480x272  background shown while the icon is selected

Run from the project root:  python3 tools/make_art.py
"""
import os
import struct
import zlib

# NyaLauncy theme colors (from ui.h, converted from ABGR to RGB)
BG     = (0x18, 0x10, 0x20)
BG2    = (0x2A, 0x18, 0x3A)
SEL    = (0x58, 0x28, 0x70)
LINE   = (0x60, 0x48, 0x70)
TEXT   = (0xF0, 0xF0, 0xF0)
PINK   = (0xFF, 0x69, 0xB4)
BLUE   = (0x60, 0xD0, 0xFF)
INK    = (0x0C, 0x08, 0x12)
LENS   = (0xC8, 0xEE, 0xFF)

# Nya the NerdCat with her glasses. '.' is transparent.
CAT = [
    ".K..............K.",
    ".KK............KK.",
    ".KPK..........KPK.",
    ".KPPKKKKKKKKKKPPK.",
    ".KWWWWWWWWWWWWWWK.",
    "KWWWWWWWWWWWWWWWWK",
    "KWBBBBBWWWWBBBBBWK",
    "KWBLLLBBBBBBLLLBWK",
    "KWBLELBWWWWBLELBWK",
    "KWBBBBBWWWWBBBBBWK",
    "KWWWWWWWPPWWWWWWWK",
    "KWWWWWWKWWKWWWWWWK",
    ".KWWWWWWKKWWWWWWK.",
    "..KWWWWWWWWWWWWK..",
    "...KKKKKKKKKKKK...",
]
CAT_COLORS = {"K": INK, "W": TEXT, "P": PINK, "B": BLUE, "L": LENS, "E": INK}

FONT = {  # 5x7, only the letters we need
    "N": ["10001", "11001", "10101", "10011", "10001", "10001", "10001"],
    "L": ["10000", "10000", "10000", "10000", "10000", "10000", "11111"],
    "y": ["00000", "00000", "10001", "10001", "01111", "00001", "01110"],
    "a": ["00000", "00000", "01110", "00001", "01111", "10001", "01111"],
    "u": ["00000", "00000", "10001", "10001", "10001", "10011", "01101"],
    "n": ["00000", "00000", "10110", "11001", "10001", "10001", "10001"],
    "c": ["00000", "00000", "01110", "10000", "10000", "10001", "01110"],
}


class Image:
    def __init__(self, w, h, fill=(0, 0, 0, 0)):
        self.w, self.h = w, h
        self.px = [list(fill) for _ in range(w * h)]

    def set(self, x, y, rgb, a=255):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.px[y * self.w + x] = [rgb[0], rgb[1], rgb[2], a]

    def rect(self, x, y, w, h, rgb, a=255):
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                self.set(xx, yy, rgb, a)

    def save(self, path):
        raw = b"".join(
            b"\x00" + bytes(c for p in self.px[y * self.w:(y + 1) * self.w] for c in p)
            for y in range(self.h))
        def chunk(tag, data):
            return (struct.pack(">I", len(data)) + tag + data +
                    struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))
        with open(path, "wb") as f:
            f.write(b"\x89PNG\r\n\x1a\n")
            f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", self.w, self.h, 8, 6, 0, 0, 0)))
            f.write(chunk(b"IDAT", zlib.compress(raw, 9)))
            f.write(chunk(b"IEND", b""))


def draw_sprite(img, rows, colors, x0, y0, scale):
    for r, row in enumerate(rows):
        for c, ch in enumerate(row):
            if ch in colors:
                img.rect(x0 + c * scale, y0 + r * scale, scale, scale, colors[ch])


def draw_text(img, text, x0, y0, scale, color_of):
    x = x0
    for i, ch in enumerate(text):
        glyph = FONT[ch]
        for r, row in enumerate(glyph):
            for c, bit in enumerate(row):
                if bit == "1":
                    img.rect(x + c * scale, y0 + r * scale, scale, scale, color_of(i))
        x += 6 * scale
    return x


def text_width(text, scale):
    return len(text) * 6 * scale - scale


def lerp(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


def make_icon():
    img = Image(144, 80)
    # rounded card with a pink frame
    for y in range(80):
        for x in range(144):
            cx = min(x, 143 - x)
            cy = min(y, 79 - y)
            if cx < 4 and cy < 4 and (4 - cx) ** 2 + (4 - cy) ** 2 > 17:
                continue
            edge = cx < 2 or cy < 2
            img.set(x, y, PINK if edge else lerp(BG2, BG, y / 79))
    # Nya, centered, and the name below
    scale = 3
    cw = len(CAT[0]) * scale
    draw_sprite(img, CAT, CAT_COLORS, (144 - cw) // 2, 6, scale)
    name, ts = "NyaLauncy", 2
    draw_text(img, name, (144 - text_width(name, ts)) // 2, 56, ts,
              lambda i: PINK if i < 3 else TEXT)
    return img


def make_background():
    img = Image(480, 272)
    for y in range(272):
        row = lerp(BG2, BG, y / 271)
        for x in range(480):
            img.set(x, y, row)
    # faint grid, like the launcher's text cells
    for y in range(0, 272, 8):
        for x in range(0, 480, 2):
            img.set(x, y, lerp(img.px[y * 480 + x][:3], LINE, 0.25))
    # a few twinkles
    for (x, y) in [(40, 30), (120, 70), (210, 24), (300, 50), (70, 200), (180, 230), (260, 180)]:
        for d in range(-2, 3):
            img.set(x + d, y, LINE)
            img.set(x, y + d, LINE)
        img.set(x, y, BLUE)
    # big Nya on the right
    scale = 8
    x0, y0 = 480 - len(CAT[0]) * scale - 28, 272 - len(CAT) * scale - 30
    draw_sprite(img, CAT, CAT_COLORS, x0, y0, scale)
    return img


if __name__ == "__main__":
    os.makedirs("assets", exist_ok=True)
    make_icon().save("assets/ICON0.PNG")
    make_background().save("assets/PIC1.PNG")
    print("wrote assets/ICON0.PNG and assets/PIC1.PNG")
