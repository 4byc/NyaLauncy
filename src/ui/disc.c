// A spinning vinyl record for Nerd Mode while music plays, like a music
// app's "now playing" screen. The song's cover (ID3 picture, JPEG or PNG)
// is the record's label and turns with it; without a cover the label is
// drawn in the theme's colors.
//
// The grooves and the shine do not change as the record turns, so they are
// drawn once; each frame only the label in the middle is turned and redrawn.
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "ui.h"
#include "icon.h"
#include "id3_core.h"
#include "disc.h"

#define ART      64                     // the label picture, ART x ART pixels
#define TAG_MAX  (1024 * 1024)          // bigger tags are not read

static u32  art[ART * ART];             // 0x00BBGGRR
static int  has_cover;
static char art_path[256];

static u32 rgb(int r, int g, int b) { return (u32)r | (u32)g << 8 | (u32)b << 16; }

static u32 mix(u32 a, u32 b, int t) {       // t: 0 = a .. 256 = b
    u32 r = 0;
    for (int s = 0; s < 24; s += 8) {
        int ca = (a >> s) & 0xFF, cb = (b >> s) & 0xFF;
        r |= (u32)((ca + (cb - ca) * t / 256) & 0xFF) << s;
    }
    return r;
}

// The label without a cover: theme colors, a ring and a light wedge, so
// the turning can be seen.
static void plain_label(void) {
    for (int y = 0; y < ART; y++)
        for (int x = 0; x < ART; x++) {
            int dx = x - ART / 2, dy = y - ART / 2, d2 = dx * dx + dy * dy;
            u32 c = COL_ACCENT;
            if (d2 > 26 * 26) c = mix(COL_ACCENT, COL_BG, 90);
            else if (d2 > 22 * 22 && d2 < 24 * 24) c = COL_ACCENT2;
            if (dx > 0 && dy < 0 && dy > -dx / 2) c = mix(c, COL_TITLE, 110);
            art[y * ART + x] = c;
        }
}

// Reads the cover of an MP3 into art[]. Returns 1 if it has one.
static int read_cover(const char *path) {
    SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0);
    if (fd < 0) return 0;
    unsigned char head[10];
    int ok = 0;
    if (sceIoRead(fd, head, 10) == 10) {
        int size = id3_size(head, 10);
        if (size > 10 && size <= TAG_MAX) {
            unsigned char *tag = malloc(size);
            if (tag) {
                sceIoLseek32(fd, 0, PSP_SEEK_SET);
                unsigned int off, len;
                if (sceIoRead(fd, tag, size) == size && id3_picture(tag, size, &off, &len) == 0) {
                    int w, h;
                    unsigned char *px = icon_decode(tag + off, len, &w, &h);
                    if (px && w > 0 && h > 0) {
                        // box-average down to ART x ART (covers are often 500x500+)
                        for (int y = 0; y < ART; y++)
                            for (int x = 0; x < ART; x++) {
                                int x0 = x * w / ART, x1 = (x + 1) * w / ART;
                                int y0 = y * h / ART, y1 = (y + 1) * h / ART;
                                if (x1 <= x0) x1 = x0 + 1;
                                if (y1 <= y0) y1 = y0 + 1;
                                int sr = 0, sg = 0, sb = 0, n = 0;
                                for (int j = y0; j < y1; j += 2)
                                    for (int i = x0; i < x1; i += 2) {
                                        const unsigned char *p = px + (j * w + i) * 4;
                                        sr += p[0]; sg += p[1]; sb += p[2]; n++;
                                    }
                                art[y * ART + x] = rgb(sr / n, sg / n, sb / n);
                            }
                        ok = 1;
                    }
                    icon_image_free(px);
                }
                free(tag);
            }
        }
    }
    sceIoClose(fd);
    return ok;
}

void disc_load(const char *path) {
    if (!path) path = "";
    if (art_path[0] && !strcmp(art_path, path)) return;
    snprintf(art_path, sizeof(art_path), "%s", path);
    has_cover = path[0] && read_cover(path);
    if (!has_cover) plain_label();
}

int disc_has_cover(void) { return has_cover; }

void disc_forget(void) { art_path[0] = '\0'; }

// The record without its label: grooves and a fixed shine.
void disc_draw_record(int cx, int cy, int r) {
    int stride;
    u32 *v = ui_vram(&stride);
    if (!v) return;
    int rl = r * 62 / 100;
    for (int y = -r; y <= r; y++) {
        if (cy + y < 0 || cy + y >= 272) continue;
        for (int x = -r; x <= r; x++) {
            if (cx + x < 0 || cx + x >= 480) continue;
            int d2 = x * x + y * y;
            if (d2 > r * r || d2 < rl * rl) continue;
            float d = sqrtf((float)d2);
            int g = 22 + (((int)d % 3) == 0 ? 10 : 0);                  // grooves
            if (d > r - 2) g = 50;                                       // the edge
            // shine: a soft light across the top-left and bottom-right
            float c = (x - y) / (d + 0.01f) * 0.7071f;                   // cos to the 45 degree line
            float s = 1 - fabsf(c * c - 1) * 3;                          // near both ends
            if (s > 0) g += (int)(s * 26);
            v[(cy + y) * stride + cx + x] = 0xFF000000 | rgb(g, g, g + 4);
        }
    }
}

// The label, turned by angle (radians), with the spindle hole.
void disc_draw_label(int cx, int cy, int r, float angle) {
    int stride;
    u32 *v = ui_vram(&stride);
    if (!v) return;
    int rl = r * 62 / 100;
    float cs = cosf(angle), sn = sinf(angle), scale = ART / (2.0f * rl);
    for (int y = -rl; y < rl; y++) {
        if (cy + y < 0 || cy + y >= 272) continue;
        for (int x = -rl; x < rl; x++) {
            int d2 = x * x + y * y;
            if (d2 >= rl * rl) continue;
            u32 col;
            if (d2 <= 9) col = COL_BG;                                   // spindle hole
            else if (d2 <= 16) col = rgb(200, 200, 200);
            else {
                int u = (int)((x * cs + y * sn) * scale + ART / 2);
                int w = (int)((-x * sn + y * cs) * scale + ART / 2);
                u = u < 0 ? 0 : u >= ART ? ART - 1 : u;
                w = w < 0 ? 0 : w >= ART ? ART - 1 : w;
                col = art[w * ART + u];
                if (d2 >= (rl - 1) * (rl - 1)) col = mix(col, 0, 120);  // a thin rim
            }
            v[(cy + y) * stride + cx + x] = 0xFF000000 | col;
        }
    }
}
