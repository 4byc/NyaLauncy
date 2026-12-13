// Screenshots of NyaLauncy itself: L+R+SELECT, like PRXshot in games. Saved as 24-bit
// BMP in PSP/SCREENSHOT/NyaLauncy (PRXshot crashes the PSP inside the
// launcher, so it is only used in games).
#include <pspkernel.h>
#include <pspdisplay.h>
#include <stdio.h>
#include <string.h>
#include "shot.h"

// PSP Go internal storage, or the Memory Stick on models without one.
static const char *shot_root(void) {
    SceUID d = sceIoDopen("ef0:/");
    if (d < 0) return "ms0:";
    sceIoDclose(d);
    return "ef0:";
}

static void put32(unsigned char *p, unsigned v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }

int shot_save(char *name, int cap) {
    void *top; int width, fmt;
    sceDisplayGetFrameBuf(&top, &width, &fmt, PSP_DISPLAY_SETBUF_IMMEDIATE);
    if (!top || fmt != PSP_DISPLAY_PIXEL_FORMAT_8888) return -1;
    const unsigned *fb = (const unsigned *)((unsigned)top | 0x40000000);

    const char *root = shot_root();
    char dir[48], path[64];
    snprintf(dir, sizeof(dir), "%s/PSP/SCREENSHOT", root);
    sceIoMkdir(dir, 0777);
    snprintf(dir, sizeof(dir), "%s/PSP/SCREENSHOT/NyaLauncy", root);
    sceIoMkdir(dir, 0777);
    SceIoStat st;
    int n = 1;
    for (; n < 10000; n++) {
        snprintf(path, sizeof(path), "%s/NYA_%04d.BMP", dir, n);
        if (sceIoGetstat(path, &st) < 0) break;
    }
    if (n >= 10000) return -1;
    SceUID fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
    if (fd < 0) return -1;

    enum { W = 480, H = 272, ROW = W * 3 };
    unsigned char head[54];
    memset(head, 0, sizeof(head));
    head[0] = 'B'; head[1] = 'M';
    put32(head + 2, 54 + ROW * H); put32(head + 10, 54); put32(head + 14, 40);
    put32(head + 18, W); put32(head + 22, H);
    head[26] = 1; head[28] = 24;
    put32(head + 34, ROW * H);
    int ok = sceIoWrite(fd, head, 54) == 54;
    static unsigned char row[ROW];
    for (int y = H - 1; ok && y >= 0; y--) {        // BMP rows go bottom-up
        const unsigned *src = fb + y * width;
        for (int x = 0; x < W; x++) {               // ABGR -> BGR
            unsigned p = src[x];
            row[x * 3] = p >> 16; row[x * 3 + 1] = p >> 8; row[x * 3 + 2] = p;
        }
        ok = sceIoWrite(fd, row, ROW) == ROW;
    }
    sceIoClose(fd);
    sceIoSync(root, 0);
    if (!ok) { sceIoRemove(path); return -1; }
    snprintf(name, cap, "NYA_%04d.BMP", n);
    return 0;
}
