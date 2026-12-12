// Startup splash, in the spirit of the Steam Deck boot: a point of light
// grows in the dark, pixels stream in from all sides and settle into Nya's
// face, the logo flashes once with a ring of light, then the name fades in.
// The theme effect (petals, stars...) drifts behind it. About 2 seconds;
// any button skips it. Off with Settings > Intro.
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "ui.h"
#include "config.h"
#include "intro.h"
#include "fx.h"

#define printf pspDebugScreenPrintf

#define LOGO_W 15
#define LOGO_H 13
#define SCALE  5                        // each logo pixel is a 5x5 block
#define LX     (240 - LOGO_W * SCALE / 2)
#define LY     62
#define CX     240
#define CY     (LY + LOGO_H * SCALE / 2)

static const char *logo[LOGO_H] = {
    "#.............#",
    "##...........##",
    "###.........###",
    "####.......####",
    "###############",
    "###############",
    "###..#####..###",
    "###..#####..###",
    "###############",
    "######.#.######",
    "#######.#######",
    ".#############.",
    "..###########..",
};

#define MAXB (LOGO_W * LOGO_H)
static struct { short tx, ty, sx, sy, px, py, delay; } blk[MAXB];
static int nblk;

static int skipped(void) {
    SceCtrlData pad;
    sceCtrlPeekBufferPositive(&pad, 1);
    return (pad.Buttons & 0xFFFF) != 0;
}

// Blends two 0x00BBGGRR colors; t from 0 (a) to 256 (b).
static u32 mix(u32 a, u32 b, int t) {
    u32 r = 0;
    for (int s = 0; s < 24; s += 8) {
        int ca = (a >> s) & 0xFF, cb = (b >> s) & 0xFF;
        r |= (u32)((ca + (cb - ca) * t / 256) & 0xFF) << s;
    }
    return r;
}

static float ease_out(float t) { t = 1 - t; return 1 - t * t * t; }

// One frame: theme effect, then wait for the screen. 1 if skipped.
static int frame(int *n) {
    if (++*n % 2 == 0) fx_step();
    sceDisplayWaitVblankStart();
    return skipped();
}

static void draw_logo(u32 col) {
    for (int i = 0; i < nblk; i++) ui_px_rect(blk[i].tx, blk[i].ty, SCALE - 1, SCALE - 1, col);
}

static void circle(int r, u32 col) {
    int steps = r * 7;
    for (int a = 0; a < steps; a++) {
        float t = a * 6.2831853f / steps;
        ui_px_rect(CX + (int)(cosf(t) * r), CY + (int)(sinf(t) * r), 2, 2, col);
    }
}

static void center_text(int row, const char *s, u32 col) {
    pspDebugScreenSetXY((68 - (int)strlen(s)) / 2, row);
    ui_color(col, COL_BG);
    printf("%s", s);
}

void intro_play(void) {
    if (!g_intro) return;
    ui_color(COL_TEXT, COL_BG);
    pspDebugScreenClear();
    // Buttons still held from the boot (e.g. SELECT) must not skip at once
    for (int i = 0; i < 30 && skipped(); i++) sceDisplayWaitVblankStart();
    fx_area(0, 0, 479, 271, 40);
    int n = 0;

    // 1. A point of light grows in the middle, then goes out
    for (int f = 0; f <= 16; f++) {
        int r = (int)(ease_out(f / 16.0f) * 9);
        u32 c = mix(COL_BG, COL_TITLE, f < 12 ? 256 : (16 - f) * 64);
        ui_px_rect(CX - r, CY - r, 2 * r + 1, 2 * r + 1, c);
        if (frame(&n)) goto done;
    }
    ui_px_rect(CX - 10, CY - 10, 21, 21, COL_BG);

    // 2. Pixels stream in from all sides and settle into the logo
    nblk = 0;
    for (int y = 0; y < LOGO_H; y++)
        for (int x = 0; x < LOGO_W; x++) {
            if (logo[y][x] != '#') continue;
            float a = (rand() % 628) / 100.0f, d = 170 + rand() % 120;
            blk[nblk].tx = LX + x * SCALE;  blk[nblk].ty = LY + y * SCALE;
            blk[nblk].sx = blk[nblk].tx + (int)(cosf(a) * d);
            blk[nblk].sy = blk[nblk].ty + (int)(sinf(a) * d);
            blk[nblk].px = -100;
            blk[nblk].delay = rand() % 16;
            nblk++;
        }
    for (int f = 0; f <= 46; f++) {
        for (int i = 0; i < nblk; i++)                  // erase the old spots first...
            if (blk[i].px > -100) ui_px_rect(blk[i].px, blk[i].py, SCALE - 1, SCALE - 1, COL_BG);
        for (int i = 0; i < nblk; i++) {                // ...then draw the new ones
            float t = (f - blk[i].delay) / 30.0f;
            if (t < 0) { blk[i].px = -100; continue; }
            if (t > 1) t = 1;
            float e = ease_out(t);
            int x = blk[i].sx + (int)((blk[i].tx - blk[i].sx) * e);
            int y = blk[i].sy + (int)((blk[i].ty - blk[i].sy) * e);
            if (x < 0 || y < 0 || x > 479 - SCALE || y > 271 - SCALE) { blk[i].px = -100; continue; }
            blk[i].px = x; blk[i].py = y;
            ui_px_rect(x, y, SCALE - 1, SCALE - 1, mix(COL_DIM, COL_ACCENT, (int)(e * 256)));
        }
        if (frame(&n)) goto done;
    }
    draw_logo(COL_ACCENT);

    // 3. One flash, and a ring of light spreads out from it
    for (int f = 0; f <= 24; f++) {
        draw_logo(mix(COL_ACCENT, COL_TITLE, f < 4 ? f * 64 : (24 - f) * 256 / 20));
        int r = 52 + f * 3;
        if (f > 0) circle(r - 3, COL_BG);
        if (f < 24) circle(r, mix(COL_ACCENT2, COL_BG, f * 256 / 24));
        if (frame(&n)) goto done;
    }
    draw_logo(COL_ACCENT);

    // 4. The name fades in under it
    for (int f = 0; f <= 20; f++) {
        center_text(19, "N y a L a u n c y", mix(COL_BG, COL_TITLE, f * 256 / 20));
        if (f >= 8)
            center_text(21, "Compact Launcher for PSP Go", mix(COL_BG, COL_DIM, (f - 8) * 256 / 12));
        if (frame(&n)) goto done;
    }
    for (int f = 0; f < 40; f++) if (frame(&n)) goto done;
done:
    fx_clear();
    ui_fx_header();
    ui_color(COL_TEXT, COL_BG);
}
