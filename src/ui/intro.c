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

#define LOGO_W 18
#define LOGO_H 15
#define SCALE  5                        // each logo pixel is a 5x5 block
#define LX     (240 - LOGO_W * SCALE / 2)
#define LY     58
#define CX     240
#define CY     (LY + LOGO_H * SCALE / 2)

// Nya with her glasses, as on the XMB icon (tools/make_art.py).
// K outline, W face, P ears and nose (theme accent), B frames, L lenses,
// E pupils.
static const char *logo[LOGO_H] = {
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
};

static u32 logo_color(char c) {             // 0x00BBGGRR
    switch (c) {
    case 'W': return 0x00F0F0F0;
    case 'P': return COL_ACCENT;
    case 'B': return 0x00FFD060;
    case 'L': return 0x00FFEEC8;
    case 'E': return 0x00120810;
    default:  return COL_LINE;              // the outline, soft on the dark
    }
}

#define MAXB (LOGO_W * LOGO_H)
static struct { short tx, ty, sx, sy, px, py, delay; u32 col; } blk[MAXB];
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

// Each block in its own color, mixed toward `to` by t (0..256).
static void draw_logo(u32 to, int t) {
    for (int i = 0; i < nblk; i++)
        ui_px_rect(blk[i].tx, blk[i].ty, SCALE, SCALE, mix(blk[i].col, to, t));
}

static void circle(int r, u32 col) {
    int steps = r * 7;
    for (int a = 0; a < steps; a++) {
        float t = a * 6.2831853f / steps;
        ui_px_rect(CX + (int)(cosf(t) * r), CY + (int)(sinf(t) * r), 2, 2, col);
    }
}


// ---------- the theme's own Nya scene, after the logo ----------
// Each frame is 4 lines of 20 columns, printed small and then doubled.
#define SC_W 20
#define SC_H 4
#define SC_X 14                         // cell column; doubled it is centered
#define SC_Y 8

typedef struct { const char *l[SC_H]; int frames; } Shot;
typedef struct { Shot shot[5]; int lead[SC_H]; } Scene;   // lead: color per line

enum { C_ACC, C_ACC2, C_TXT, C_DIM, C_WARN };

static const Scene scenes[THEME_COUNT] = {
    {   // Classic: Professor Nya reads, pushes up her glasses, closes the book
        { { { "   /\\_/\\            ", "  ( o-o )    _____  ", "  (  _  )   |C    | ", " __u___u____|_ASM_|_" }, 40 },
          { { "   /\\_/\\            ", "  ( 0-0 )/   _____  ", "  (  _  )   |C    | ", " __u___u____|_ASM_|_" }, 30 },
          { { "   /\\_/\\       *    ", "  ( ^-o )           ", "  (  w  )   [=====] ", " __u___u____[=====]_" }, 50 } },
        { C_ACC, C_ACC, C_TXT, C_WARN } },
    {   // Midnight: Dreamer Nya sleeps on the moon, yawns, wakes up
        { { { "   /\\_/\\  z Z       ", "  ( -.- )           ", " (__u___u__)        ", "  \\________/        " }, 40 },
          { { "   /\\_/\\     Z      ", "  ( -.- )  z        ", " (__u___u__)        ", "  \\________/        " }, 25 },
          { { "   /\\_/\\            ", "  ( >O< )  ~yawn~   ", " (__u___u__)        ", "  \\________/        " }, 35 },
          { { "   /\\_/\\       *    ", "  ( o.o )  *     *  ", " (__u___u__)        ", "  \\________/        " }, 40 } },
        { C_ACC, C_ACC, C_TXT, C_WARN } },
    {   // Sakura: Tea Nya sips her ocha
        { { { "   /\\_/\\     ) )    ", "  ( o.o )    c[_]   ", " /(  _  )\\ ======== ", " ~~u~~~u~~~~~~~~~~~~" }, 35 },
          { { "   /\\_/\\  ) )       ", "  ( -.- )c[_]       ", " /(  3  )\\ ======== ", " ~~u~~~u~~~~~~~~~~~~" }, 50 },
          { { "   /\\_/\\     ) )    ", "  ( ^w^ )    c[_]   ", " /(  w  )\\ ======== ", " ~~u~~~u~~~~~~~~~~~~" }, 45 } },
        { C_ACC, C_ACC, C_TXT, C_DIM } },
    {   // Matrix: Hacker Nya types the boot command
        { { { "   /\\_/\\            ", "  ( 0.1 )  > _      ", " (  _  )_[=======]  ", " [#################]" }, 20 },
          { { "   /\\_/\\            ", "  ( 0.1 )  > bo_    ", " (  _  )_[=======]  ", " [#################]" }, 15 },
          { { "   /\\_/\\            ", "  ( 1.0 )  > boot n_", " (  _  )_[=======]  ", " [#################]" }, 15 },
          { { "   /\\_/\\            ", "  ( 0.1 )  > boot ny", " (  _  )_[=======]  ", " [#################]" }, 20 },
          { { "   /\\_/\\            ", "  ( 1.1 )  [ OK ]   ", " (  w  )_[=======]  ", " [#################]" }, 45 } },
        { C_ACC, C_ACC2, C_TXT, C_DIM } },
};

static u32 lead_col(int c) {
    switch (c) {
    case C_ACC:  return COL_ACCENT;
    case C_ACC2: return COL_ACCENT2;
    case C_DIM:  return COL_DIM;
    case C_WARN: return COL_WARN;
    default:     return COL_TEXT;
    }
}

static void draw_shot(const Scene *s, const Shot *sh) {
    fx_clear();                         // no particle gets doubled with the art
    for (int r = 0; r < SC_H; r++) {
        pspDebugScreenSetXY(SC_X, SC_Y + r);
        ui_color(lead_col(s->lead[r]), COL_BG);
        printf("%-20.20s", sh->l[r]);
    }
    ui_px_scale2(SC_X * UI_CELL_W, SC_Y * UI_CELL_H, SC_W * UI_CELL_W, SC_H * UI_CELL_H);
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
            if (logo[y][x] == '.') continue;
            blk[nblk].col = logo_color(logo[y][x]);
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
            ui_px_rect(x, y, SCALE - 1, SCALE - 1, mix(COL_DIM, blk[i].col, (int)(e * 256)));
        }
        if (frame(&n)) goto done;
    }
    draw_logo(0, 0);

    // 3. One flash, and a ring of light spreads out from it
    for (int f = 0; f <= 24; f++) {
        draw_logo(0x00FFFFFF, f < 4 ? f * 48 : (24 - f) * 192 / 20);
        int r = 56 + f * 3;
        if (f > 0) circle(r - 3, COL_BG);
        if (f < 24) circle(r, mix(COL_ACCENT2, COL_BG, f * 256 / 24));
        if (frame(&n)) goto done;
    }
    draw_logo(0, 0);

    // 4. The logo fades away and the theme's Nya scene plays; the name
    //    fades in under it
    for (int f = 0; f <= 10; f++) {
        draw_logo(COL_BG, f * 256 / 10);
        if (frame(&n)) goto done;
    }
    ui_px_rect(LX - 2, LY - 2, LOGO_W * SCALE + 4, LOGO_H * SCALE + 4, COL_BG);
    {
        const Scene *s = &scenes[g_theme >= 0 && g_theme < THEME_COUNT ? g_theme : 0];
        int t = 0;
        for (int k = 0; k < 5 && s->shot[k].frames; k++) {
            draw_shot(s, &s->shot[k]);
            for (int f = 0; f < s->shot[k].frames; f++, t++) {
                if (t <= 20) center_text(19, "N y a L a u n c y", mix(COL_BG, COL_TITLE, t * 256 / 20));
                if (t >= 8 && t <= 20)
                    center_text(21, "Compact Launcher for PSP Go", mix(COL_BG, COL_DIM, (t - 8) * 256 / 12));
                if (frame(&n)) goto done;
            }
        }
    }
    for (int f = 0; f < 20; f++) if (frame(&n)) goto done;
done:
    fx_clear();
    ui_fx_header();
    ui_color(COL_TEXT, COL_BG);
}
