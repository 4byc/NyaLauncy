// Game music preview: a game's SND0.AT3 plays quietly while the cursor
// rests on it, like the XMB. Decoded by the PSP's ATRAC codec in a thread.
#include <pspkernel.h>
#include <pspaudio.h>
#include <pspatrac3.h>
#include <psputility.h>
#include <pspiofilemgr.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <malloc.h>
#include "config.h"
#include "isoinfo_core.h"
#include "preview.h"
#include "player.h"

#define SND_MAX   (1024 * 1024)         // bigger SND0s are skipped
#define VOLUME    (PSP_AUDIO_VOLUME_MAX / 2)

static volatile int stop_flag;
static SceUID thread = -1;
static unsigned char *data;
static int modules_ok = -1;             // -1 not tried, 0 failed, 1 loaded

static int fd_read(void *ctx, unsigned int off, void *buf, unsigned int len) {
    SceUID fd = *(SceUID *)ctx;
    if (sceIoLseek32(fd, off, PSP_SEEK_SET) != (int)off) return -1;
    return sceIoRead(fd, buf, len);
}

static int load_modules(void) {
    if (modules_ok < 0) {
        int a = sceUtilityLoadModule(PSP_MODULE_AV_AVCODEC);
        int b = sceUtilityLoadModule(PSP_MODULE_AV_ATRAC3PLUS);
        // 0x80020139 / 0x80111102: already loaded (e.g. by the music player), which is fine
        modules_ok = (a >= 0 || a == (int)0x80020139 || a == (int)0x80111102) &&
                     (b >= 0 || b == (int)0x80020139 || b == (int)0x80111102);
    }
    return modules_ok;
}

static int play_thread(SceSize args, void *argp) {
    (void)args;
    int size = *(int *)argp;
    int id = sceAtracSetDataAndGetID(data, size);
    if (id < 0) return 0;
    sceAtracSetLoopNum(id, -1);                      // loop like the XMB
    int max = 0;
    if (sceAtracGetMaxSample(id, &max) < 0 || max <= 0 || max > 2048) { sceAtracReleaseAtracID(id); return 0; }
    int ch = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, max, PSP_AUDIO_FORMAT_STEREO);
    if (ch < 0) { sceAtracReleaseAtracID(id); return 0; }
    u16 *out = memalign(64, max * 4);
    if (out) {
        while (!stop_flag) {
            int n = 0, end = 0, remain = 0;
            if (sceAtracDecodeData(id, out, &n, &end, &remain) < 0 || end) break;
            if (n > 0) {
                if (n < max) memset((char *)out + n * 4, 0, (max - n) * 4);
                sceAudioOutputBlocking(ch, VOLUME, out);
            }
        }
        free(out);
    }
    sceAudioChRelease(ch);
    sceAtracReleaseAtracID(id);
    return 0;
}

void preview_stop(void) {
    if (thread >= 0) {
        stop_flag = 1;
        sceKernelWaitThreadEnd(thread, NULL);
        sceKernelDeleteThread(thread);
        thread = -1;
    }
    if (data) { free(data); data = NULL; }
}

int preview_play(const char *path) {
    preview_stop();
    if (!g_preview) return -1;
    if (player_active() && !player_paused()) return -1;     // music is playing
    const char *dot = strrchr(path, '.');
    int is_pbp = dot && !strcasecmp(dot, ".PBP");
    if (!is_pbp && !(dot && !strcasecmp(dot, ".ISO"))) return -1;
    if (!load_modules()) return -2;
    SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0);
    if (fd < 0) return -3;
    unsigned int off = 0, size = 0;
    int r = is_pbp ? pbp_find_entry(fd_read, &fd, PBP_SND0, &off, &size)
                   : iso_find_file(fd_read, &fd, "SND0.AT3", &off, &size);
    if (r < 0 || size == 0 || size > SND_MAX) { sceIoClose(fd); return -4; }
    data = memalign(64, size);
    if (!data) { sceIoClose(fd); return -5; }
    int n = fd_read(&fd, off, data, size);
    sceIoClose(fd);
    if (n != (int)size) { free(data); data = NULL; return -6; }
    stop_flag = 0;
    thread = sceKernelCreateThread("nya_preview", play_thread, 0x14, 0x4000, 0, NULL);
    if (thread < 0) { free(data); data = NULL; return -7; }
    static int arg;
    arg = (int)size;
    sceKernelStartThread(thread, sizeof(arg), &arg);
    return 0;
}
