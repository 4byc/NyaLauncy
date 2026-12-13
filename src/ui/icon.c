// Game pictures: ICON0.PNG / PIC1.PNG read from an ISO or EBOOT.PBP,
// decoded with stb_image, and written straight into the frame buffer.
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspiofilemgr.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <malloc.h>
#include "ui.h"
#include "icon.h"
#include "isoinfo_core.h"

#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG                  // album covers in MP3s
#define STBI_NO_STDIO
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

static const struct { const char *iso_name; int pbp_entry; unsigned int max; } kinds[2] = {          // [0] ICON0 (also the Home cards), [1] PIC1
    { "ICON0.PNG", PBP_ICON0, 256 * 1024 },
    { "PIC1.PNG",  PBP_PIC1,  1024 * 1024 },
};

static struct { unsigned char *px; int w, h; char path[256]; } slots[PIC_SLOTS];

static int fd_read(void *ctx, unsigned int off, void *buf, unsigned int len) {
    SceUID fd = *(SceUID *)ctx;
    if (sceIoLseek32(fd, off, PSP_SEEK_SET) != (int)off) return -1;
    return sceIoRead(fd, buf, len);
}

void icon_free(int s) {
    if (s < 0 || s >= PIC_SLOTS) return;
    if (slots[s].px) stbi_image_free(slots[s].px);
    slots[s].px = NULL;
    slots[s].w = slots[s].h = 0;
    slots[s].path[0] = '\0';
}

int icon_load(int s, const char *path) {
    if (s < 0 || s >= PIC_SLOTS) return -1;
    if (slots[s].path[0] && !strcmp(slots[s].path, path)) return slots[s].px ? 0 : -1;
    icon_free(s);
    snprintf(slots[s].path, sizeof(slots[s].path), "%s", path);   // remember misses too
    const char *dot = strrchr(path, '.');
    int is_pbp = dot && !strcasecmp(dot, ".PBP");
    if (!is_pbp && !(dot && !strcasecmp(dot, ".ISO"))) return -1;
    SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0);
    if (fd < 0) return -2;
    unsigned int off = 0, size = 0;
    int r = is_pbp ? pbp_find_entry(fd_read, &fd, kinds[s == PIC_PIC1].pbp_entry, &off, &size)
                   : iso_find_file(fd_read, &fd, kinds[s == PIC_PIC1].iso_name, &off, &size);
    if (r < 0 && !is_pbp)               // a UMD Video keeps its pictures in UMD_VIDEO/
        r = iso_find_in(fd_read, &fd, "UMD_VIDEO", kinds[s == PIC_PIC1].iso_name, &off, &size);
    if (r < 0 || size == 0 || size > kinds[s == PIC_PIC1].max) { sceIoClose(fd); return -3; }
    unsigned char *png = malloc(size);
    if (!png) { sceIoClose(fd); return -4; }
    int n = fd_read(&fd, off, png, size);
    sceIoClose(fd);
    if (n != (int)size) { free(png); return -5; }
    int comp;
    slots[s].px = stbi_load_from_memory(png, size, &slots[s].w, &slots[s].h, &comp, 4);
    free(png);
    return slots[s].px ? 0 : -6;
}

// Mixes an RGBA pixel over the theme background (both 0xAABBGGRR).
static int alpha = 255;                 // whole-picture fade, 0..255
void icon_set_alpha(int a) { alpha = a < 0 ? 0 : a > 255 ? 255 : a; }

static u32 over_bg(const unsigned char *p) {
    u32 bg = COL_BG, a = p[3] * alpha / 255;
    u32 r = (p[0] * a + (bg & 0xFF) * (255 - a)) / 255;
    u32 g = (p[1] * a + ((bg >> 8) & 0xFF) * (255 - a)) / 255;
    u32 b = (p[2] * a + ((bg >> 16) & 0xFF) * (255 - a)) / 255;
    return 0xFF000000 | (b << 16) | (g << 8) | r;
}

void icon_draw(int s, int x, int y, int w, int h) {
    if (s < 0 || s >= PIC_SLOTS || w <= 0 || h <= 0) return;
    void *top; int stride, fmt;
    sceDisplayGetFrameBuf(&top, &stride, &fmt, PSP_DISPLAY_SETBUF_IMMEDIATE);
    if (!top || fmt != PSP_DISPLAY_PIXEL_FORMAT_8888) return;
    u32 *vram = (u32 *)((u32)top | 0x40000000);       // uncached
    const unsigned char *px = slots[s].px;
    int iw = slots[s].w, ih = slots[s].h;
    // Keep the picture's shape: a square PS1 icon is not stretched to the
    // 144x80 box of a PSP one, it is centered with the background around it.
    int dw = w, dh = h;
    if (px && iw > 0 && ih > 0) {
        if (iw * h > ih * w) dh = ih * w / iw;      // wider than the box
        else dw = iw * h / ih;                      // taller (or the same)
        if (dw < 1) dw = 1;
        if (dh < 1) dh = 1;
    }
    int ox = (w - dw) / 2, oy = (h - dh) / 2;
    for (int j = 0; j < h; j++) {
        if (y + j < 0 || y + j >= 272) continue;
        u32 *row = vram + (y + j) * stride + x;
        for (int i = 0; i < w; i++) {
            if (x + i < 0 || x + i >= 480) continue;
            if (px) {
                int ii = i - ox, jj = j - oy;
                if (ii < 0 || jj < 0 || ii >= dw || jj >= dh) { row[i] = 0xFF000000 | COL_BG; continue; }
                int sx = ii * iw / dw, sy = jj * ih / dh;
                row[i] = over_bg(px + (sy * iw + sx) * 4);
            } else {
                int edge = i == 0 || j == 0 || i == w - 1 || j == h - 1;
                row[i] = 0xFF000000 | (edge ? COL_LINE : COL_BG);
            }
        }
    }
}

int icon_is(int s, const char *path) {
    return s >= 0 && s < PIC_SLOTS && slots[s].path[0] && !strcmp(slots[s].path, path);
}

// Decodes a PNG or JPEG in memory to RGBA (4 bytes a pixel). Free with
// icon_image_free(). NULL if it cannot be read.
unsigned char *icon_decode(const unsigned char *data, int len, int *w, int *h) {
    int comp;
    return stbi_load_from_memory(data, len, w, h, &comp, 4);
}

void icon_image_free(unsigned char *px) { if (px) stbi_image_free(px); }
