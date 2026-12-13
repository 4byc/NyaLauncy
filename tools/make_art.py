#!/usr/bin/env python3
"""Draws NyaLauncy's XMB art (v1 look: the boot-splash face, glow and rings),
using only the standard library.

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


# v1: the face from the boot splash (src/ui/intro.c), with Nya's glasses
# as eyes. '#' = face, 'G' = lens, 'E' = pupil, 'M' = mouth.
LOGO = [
    "#.............#",
    "##...........##",
    "###.........###",
    "####.......####",
    "###############",
    "###############",
    "##GGGG###GGGG##",
    "##GEGG###GGEG##",
    "##GGGG###GGGG##",
    "######M.M######",
    "#######M#######",
    ".#############.",
    "..###########..",
]
DEEP = (0x0B, 0x07, 0x14)
GLOW = (0xFF, 0x69, 0xB4)

FONT.update({
    "v": ["00000", "00000", "10001", "10001", "10001", "01010", "00100"],
    "1": ["00100", "01100", "00100", "00100", "00100", "00100", "01110"],
    ".": ["00000", "00000", "00000", "00000", "00000", "01100", "01100"],
    "0": ["01110", "10001", "10011", "10101", "11001", "10001", "01110"],
})


def blend(img, x, y, rgb, a):
    """Mixes rgb over the pixel at (x, y); a from 0 to 1."""
    if 0 <= x < img.w and 0 <= y < img.h and a > 0:
        p = img.px[y * img.w + x]
        img.px[y * img.w + x] = [int(p[i] + (rgb[i] - p[i]) * min(a, 1)) for i in range(3)] + [255]


def logo_cells():
    return [(c, r) for r, row in enumerate(CAT) for c, ch in enumerate(row) if ch != "."]


def draw_logo(img, x0, y0, scale, glow):
    """The face with a soft pink glow around it (glow = reach in pixels)."""
    cells = logo_cells()
    w, h = len(CAT[0]) * scale, len(CAT) * scale
    centres = [(x0 + c * scale + scale / 2, y0 + r * scale + scale / 2) for c, r in cells]
    for y in range(int(y0 - glow), int(y0 + h + glow)):
        for x in range(int(x0 - glow), int(x0 + w + glow)):
            d = min(((x - cx) ** 2 + (y - cy) ** 2) ** 0.5 for cx, cy in centres) - scale / 2
            if 0 < d < glow:
                blend(img, x, y, GLOW, 0.55 * (1 - d / glow) ** 2)
    # the glow follows the face's outline; the face itself is classic Nya
    draw_sprite(img, CAT, CAT_COLORS, x0, y0, scale)


def ring(img, cx, cy, r, rgb, a, width=1.5):
    for y in range(int(cy - r - 3), int(cy + r + 4)):
        for x in range(int(cx - r - 3), int(cx + r + 4)):
            d = abs(((x - cx) ** 2 + (y - cy) ** 2) ** 0.5 - r)
            if d < width:
                blend(img, x, y, rgb, a * (1 - d / width))


def backdrop(img, cx, cy):
    """Deep purple, lighter around (cx, cy), darker at the edges."""
    far = ((img.w) ** 2 + (img.h) ** 2) ** 0.5 * 0.6
    for y in range(img.h):
        for x in range(img.w):
            t = min(((x - cx) ** 2 + (y - cy) ** 2) ** 0.5 / far, 1)
            img.set(x, y, lerp(BG2, DEEP, t ** 0.8))


def petals_and_stars(img, seed, n, area):
    import random
    rnd = random.Random(seed)
    x0, y0, x1, y1 = area
    for i in range(n):
        x, y = rnd.randint(x0, x1), rnd.randint(y0, y1)
        if i % 3 == 0:                       # a sakura petal
            col = (0xFF, 0xB0, 0xD8) if i % 2 else (0xF8, 0x90, 0xC0)
            blend(img, x, y, col, 0.9); blend(img, x + 1, y, col, 0.9); blend(img, x, y + 1, col, 0.6)
        else:                                # a star
            blend(img, x, y, TEXT, rnd.uniform(0.25, 0.8))


def make_icon():
    img = Image(144, 80)
    backdrop(img, 40, 40)
    petals_and_stars(img, 7, 26, (2, 2, 141, 77))
    ring(img, 38, 40, 33, BLUE, 0.35)
    draw_logo(img, 38 - 18 * 3 // 2, 40 - 15 * 3 // 2, 3, 7)
    draw_text(img, "Nya", 76, 30, 2, lambda i: PINK)
    draw_text(img, "Launcy", 76, 48, 1, lambda i: TEXT)
    # a small v1 tag
    img.rect(120, 47, 19, 11, PINK)
    draw_text(img, "v1", 123, 49, 1, lambda i: DEEP)
    # rounded corners
    for y in range(80):
        for x in range(144):
            cx, cy = min(x, 143 - x), min(y, 79 - y)
            if cx < 5 and cy < 5 and (5 - cx) ** 2 + (5 - cy) ** 2 > 26:
                img.set(x, y, (0, 0, 0), 0)
    return img


def make_background():
    img = Image(480, 272)
    cx, cy = 360, 136
    backdrop(img, cx, cy)
    for y in range(0, 272, 2):               # faint scan lines
        for x in range(480):
            blend(img, x, y, DEEP, 0.18)
    petals_and_stars(img, 3, 140, (0, 0, 479, 271))
    for r, a in ((84, 0.45), (104, 0.25), (126, 0.12)):     # rings of light, like the boot
        ring(img, cx, cy, r, BLUE if r == 70 else PINK, a)
    scale = 8
    draw_logo(img, cx - 18 * scale // 2, cy - 15 * scale // 2, scale, 22)
    return img


if __name__ == "__main__":
    os.makedirs("assets", exist_ok=True)
    make_icon().save("assets/ICON0.PNG")
    make_background().save("assets/PIC1.PNG")
    print("wrote assets/ICON0.PNG and assets/PIC1.PNG")
