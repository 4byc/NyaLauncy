// Game icons: ICON0.PNG read from an ISO or EBOOT.PBP, decoded with
// stb_image, and written straight into the frame buffer next to the text.
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspiofilemgr.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <malloc.h>
#include "ui.h"
#include "icon.h"
#include "isoinfo_core.h"

#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#define ICON_FILE_MAX (256 * 1024)       // bigger ICON0s are skipped

static unsigned char *pixels;            // RGBA, w x h
static int iw, ih;

static int fd_read(void *ctx, unsigned int off, void *buf, unsigned int len) {
    SceUID fd = *(SceUID *)ctx;
    if (sceIoLseek32(fd, off, PSP_SEEK_SET) != (int)off) return -1;
    return sceIoRead(fd, buf, len);
}

void icon_free(void) {
    if (pixels) stbi_image_free(pixels);
    pixels = NULL;
    iw = ih = 0;
}

int icon_load(const char *path) {
    icon_free();
    const char *dot = strrchr(path, '.');
    int is_pbp = dot && !strcasecmp(dot, ".PBP");
    if (!is_pbp && !(dot && !strcasecmp(dot, ".ISO"))) return -1;
    SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0);
    if (fd < 0) return -2;
    unsigned int off = 0, size = 0;
    int r = is_pbp ? pbp_find_icon(fd_read, &fd, &off, &size) : iso_find_icon(fd_read, &fd, &off, &size);
    if (r < 0 || size == 0 || size > ICON_FILE_MAX) { sceIoClose(fd); return -3; }
    unsigned char *png = malloc(size);
    if (!png) { sceIoClose(fd); return -4; }
    int n = fd_read(&fd, off, png, size);
    sceIoClose(fd);
    if (n != (int)size) { free(png); return -5; }
    int comp;
    pixels = stbi_load_from_memory(png, size, &iw, &ih, &comp, 4);
    free(png);
    if (!pixels) return -6;
    return 0;
}

// Mixes an RGBA pixel over the theme background (both 0xAABBGGRR).
static u32 over_bg(const unsigned char *p) {
    u32 bg = COL_BG, a = p[3];
    u32 r = (p[0] * a + (bg & 0xFF) * (255 - a)) / 255;
    u32 g = (p[1] * a + ((bg >> 8) & 0xFF) * (255 - a)) / 255;
    u32 b = (p[2] * a + ((bg >> 16) & 0xFF) * (255 - a)) / 255;
    return 0xFF000000 | (b << 16) | (g << 8) | r;
}

void icon_draw(int x, int y, int half) {
    void *top; int stride, fmt;
    sceDisplayGetFrameBuf(&top, &stride, &fmt, PSP_DISPLAY_SETBUF_IMMEDIATE);
    if (!top || fmt != PSP_DISPLAY_PIXEL_FORMAT_8888) return;
    u32 *vram = (u32 *)((u32)top | 0x40000000);       // uncached
    int step = half ? 2 : 1;
    int w = ICON_W / step, h = ICON_H_PX / step;
    for (int j = 0; j < h; j++) {
        if (y + j < 0 || y + j >= 272) continue;
        u32 *row = vram + (y + j) * stride + x;
        for (int i = 0; i < w; i++) {
            if (x + i < 0 || x + i >= 480) continue;
            if (pixels) {
                int sx = i * step * iw / ICON_W, sy = j * step * ih / ICON_H_PX;
                row[i] = over_bg(pixels + (sy * iw + sx) * 4);
            } else {                                   // no icon: an empty frame
                int edge = i == 0 || j == 0 || i == w - 1 || j == h - 1;
                row[i] = edge ? (0xFF000000 | COL_LINE) : (0xFF000000 | COL_BG);
            }
        }
    }
}
