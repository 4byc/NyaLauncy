// Theme effects around Nya, like Steam's animated avatar frames: every
// theme gives Nya its own little weather. Classic: twinkling stars.
// Midnight: fireflies. Sakura: falling cherry petals. Matrix: green rain.
// In the header they stay in the corner around Nya; the boot intro uses the
// whole screen.
//
// The effects never damage text: a pixel is only drawn where the screen
// shows the background, and only erased if it still shows the effect's own
// color (text drawn on top in the meantime stays).
#include <pspkernel.h>
#include <pspdisplay.h>
#include <stdlib.h>
#include "ui.h"
#include "config.h"
#include "fx.h"

#define MAXP   48
#define DOTS   5                        // pixels per particle shape

typedef struct { int x, y, vx, vy, age, life; } Part;     // 8.8 fixed point x, y, vx, vy

static Part parts[MAXP];
static int  count, x0, y0, x1, y1, theme = -1;
static short drawn[MAXP][DOTS][2];      // where each particle was drawn
static u32  drawn_col[MAXP];
static int  drawn_n[MAXP];

static u32 *vram(int *stride) {
    void *top; int fmt;
    sceDisplayGetFrameBuf(&top, stride, &fmt, PSP_DISPLAY_SETBUF_IMMEDIATE);
    if (!top || fmt != PSP_DISPLAY_PIXEL_FORMAT_8888) return NULL;
    return (u32 *)((u32)top | 0x40000000);
}

static int rnd(int a, int b) { return a + rand() % (b - a + 1); }

static void spawn(Part *p, int anywhere) {
    int w = x1 - x0, h = y1 - y0;
    p->age = 0;
    switch (g_theme) {
    case 2:                             // Sakura: petals drift down and sideways
        p->x = (x0 + rnd(-10, w)) << 8;  p->y = (anywhere ? y0 + rnd(0, h) : y0 - 3) << 8;
        p->vx = rnd(40, 110);             p->vy = rnd(60, 130);
        p->life = 9999; break;
    case 3:                             // Matrix: drops fall straight and fast
        p->x = (x0 + rnd(0, w / 3) * 3) << 8; p->y = (anywhere ? y0 + rnd(0, h) : y0 - 6) << 8;
        p->vx = 0;                        p->vy = rnd(200, 420);
        p->life = 9999; break;
    case 1:                             // Midnight: fireflies float up and wobble
        p->x = (x0 + rnd(0, w)) << 8;     p->y = (y0 + rnd(0, h)) << 8;
        p->vx = 0;                        p->vy = -rnd(15, 45);
        p->life = rnd(60, 160); break;
    default:                            // Classic: stars twinkle in place
        p->x = (x0 + rnd(0, w)) << 8;     p->y = (y0 + rnd(0, h)) << 8;
        p->vx = p->vy = 0;
        p->life = rnd(40, 90); break;
    }
    if (anywhere && p->life < 9999) p->age = rnd(0, p->life - 1);
}

// The particle's pixels and color for this frame.
static int shape(const Part *p, short pts[DOTS][2], u32 *col) {
    int x = p->x >> 8, y = p->y >> 8, n = 0;
    switch (g_theme) {
    case 2: {                           // a 3-pixel petal that flips as it falls
        *col = (p->y >> 10) & 1 ? 0x00D8B0FF : 0x00C090F8;
        int flip = (p->y >> 11) & 1;
        pts[n][0] = x; pts[n++][1] = y;
        pts[n][0] = x + 1; pts[n++][1] = y + flip;
        pts[n][0] = x + (flip ? 0 : 1); pts[n++][1] = y + 1;
        break;
    }
    case 3:                             // a bright head with a short trail
        *col = COL_ACCENT;
        for (int i = 0; i < 4; i++) { pts[n][0] = x; pts[n++][1] = y - i; }
        break;
    case 1: {                           // a firefly glows on and off
        int phase = p->age * 4 / p->life;
        *col = phase == 1 || phase == 2 ? 0x0060F0FF : 0x00309080;
        pts[n][0] = x; pts[n++][1] = y;
        if (phase == 1 || phase == 2) { pts[n][0] = x + 1; pts[n++][1] = y; }
        break;
    }
    default: {                          // a star grows into a small cross and fades
        int phase = p->age * 4 / p->life;
        *col = phase == 1 || phase == 2 ? COL_TITLE : COL_DIM;
        pts[n][0] = x; pts[n++][1] = y;
        if (phase == 1 || phase == 2) {
            pts[n][0] = x - 1; pts[n++][1] = y; pts[n][0] = x + 1; pts[n++][1] = y;
            pts[n][0] = x; pts[n++][1] = y - 1; pts[n][0] = x; pts[n++][1] = y + 1;
        }
        break;
    }
    }
    return n;
}

static void erase(u32 *v, int stride, int i) {
    for (int k = 0; k < drawn_n[i]; k++) {
        int x = drawn[i][k][0], y = drawn[i][k][1];
        u32 *px = &v[y * stride + x];
        if ((*px & 0x00FFFFFF) == (drawn_col[i] & 0x00FFFFFF)) *px = 0xFF000000 | COL_BG;
    }
    drawn_n[i] = 0;
}

void fx_area(int ax0, int ay0, int ax1, int ay1, int n) {
    fx_clear();
    x0 = ax0; y0 = ay0; x1 = ax1; y1 = ay1;
    count = n > MAXP ? MAXP : n;
    theme = g_theme;
    for (int i = 0; i < count; i++) spawn(&parts[i], 1);
}

void fx_clear(void) {
    int stride;
    u32 *v = vram(&stride);
    for (int i = 0; i < count; i++) { if (v) erase(v, stride, i); else drawn_n[i] = 0; }
}

void fx_step(void) {
    if (count == 0) return;
    if (g_motion) { fx_clear(); return; }
    if (theme != g_theme) fx_area(x0, y0, x1, y1, count);     // theme changed
    int stride;
    u32 *v = vram(&stride);
    if (!v) return;
    u32 bg = COL_BG & 0x00FFFFFF;
    for (int i = 0; i < count; i++) {
        Part *p = &parts[i];
        erase(v, stride, i);
        p->x += p->vx + (g_theme == 2 || g_theme == 1 ? ((p->y >> 12) & 1 ? 30 : -30) : 0);   // sway
        p->y += p->vy;
        p->age++;
        if (p->age >= p->life || (p->y >> 8) > y1 + 4 || (p->y >> 8) < y0 - 8 || (p->x >> 8) > x1 + 4)
            spawn(p, 0);
        short pts[DOTS][2]; u32 col;
        int n = shape(p, pts, &col);
        drawn_col[i] = col;
        for (int k = 0; k < n; k++) {
            int x = pts[k][0], y = pts[k][1];
            if (x < x0 || x > x1 || y < y0 || y > y1 || x < 0 || x >= 480 || y < 0 || y >= 272) continue;
            u32 *px = &v[y * stride + x];
            if ((*px & 0x00FFFFFF) != bg) continue;          // never over text or lines
            *px = 0xFF000000 | col;
            drawn[i][drawn_n[i]][0] = x; drawn[i][drawn_n[i]][1] = y; drawn_n[i]++;
        }
    }
}
