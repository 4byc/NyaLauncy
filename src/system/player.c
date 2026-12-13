// Music player engine: MP3s from MUSIC on the internal storage and the
// Memory Stick, decoded by the PSP's own MP3 hardware (sceMp3) in a thread,
// so music keeps playing while you browse the launcher. Starting a game or
// homebrew stops it (the game takes over the whole PSP).
#include <pspkernel.h>
#include <pspaudio.h>
#include <pspmp3.h>
#include <psputility.h>
#include <pspiofilemgr.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <stdio.h>
#include <malloc.h>
#include "player.h"
#include "id3_core.h"

static Id3Info meta;                    // tags of the playing song
static volatile int upcoming = -1;      // the song after this one (chosen early, so shuffle can show it)

#define MAX_TRACKS 256
#define PATH_LEN   160
#define MP3_BUF    (64 * 1024)         // big reads, less often: fewer chances to stall the audio
#define PCM_BUF    (16 * 1152)

static char tracks[MAX_TRACKS][PATH_LEN];
static int  track_count;

static volatile int quit_flag, paused, request = -1, cur = -1, mode;
static volatile int pos_sec, dur_sec;
static volatile unsigned char levels[PLAYER_BANDS];
static SceUID thread = -1;
static int ready = -1;                  // -1 not tried, 0 failed, 1 ok

// ---------- library ----------
static int is_mp3(const char *name) {
    const char *dot = strrchr(name, '.');
    return dot && !strcasecmp(dot, ".mp3");
}

static void scan_dir(const char *dir, int depth) {
    SceUID d = sceIoDopen(dir);
    if (d < 0) return;
    SceIoDirent e;
    memset(&e, 0, sizeof(e));
    while (sceIoDread(d, &e) > 0 && track_count < MAX_TRACKS) {
        if (e.d_name[0] == '.') continue;
        char path[PATH_LEN];
        if (snprintf(path, sizeof(path), "%s/%s", dir, e.d_name) >= (int)sizeof(path)) continue;
        if (FIO_S_ISDIR(e.d_stat.st_mode)) { if (depth < 2) scan_dir(path, depth + 1); }
        else if (is_mp3(e.d_name)) strcpy(tracks[track_count++], path);
    }
    sceIoDclose(d);
}

static int by_path(const void *a, const void *b) { return strcasecmp(a, b); }

int player_scan(int with_ms) {
    if (thread >= 0) return track_count;        // keep the list while playing
    track_count = 0;
    scan_dir("ef0:/MUSIC", 0);
    if (with_ms) scan_dir("ms0:/MUSIC", 0);
    qsort(tracks, track_count, PATH_LEN, by_path);
    return track_count;
}

int player_count(void) { return track_count; }
const char *player_path(int i) { return i >= 0 && i < track_count ? tracks[i] : ""; }

// "ef0:/MUSIC/Album/01 Song.mp3" -> "01 Song"
void player_title(int i, char *out, int cap) {
    const char *p = player_path(i), *slash = strrchr(p, '/');
    snprintf(out, cap, "%s", slash ? slash + 1 : p);
    char *dot = strrchr(out, '.');
    if (dot) *dot = '\0';
}

// ---------- decoding ----------
// Why the last track failed, also appended to MUSIC.LOG next to the EBOOT,
// so problems can be read over USB.
static volatile int last_err, last_stage;
static void log_fail(const char *path, int stage, int code) {
    last_stage = stage; last_err = code;
    SceUID fd = sceIoOpen("ef0:/PSP/GAME/NyaLauncy/MUSIC.LOG", PSP_O_WRONLY | PSP_O_CREAT | PSP_O_APPEND, 0777);
    if (fd < 0) return;
    char line[256];
    int n = snprintf(line, sizeof(line), "stage %d code 0x%08X %s\n", stage, code, path);
    sceIoWrite(fd, line, n);
    sceIoClose(fd);
}

// Loads the MP3 codec. A failure is logged with its code and tried again
// next time (it is not remembered).
static int load_modules(void) {
    if (ready > 0) return 1;
    int a = sceUtilityLoadModule(PSP_MODULE_AV_AVCODEC);
    if (a < 0 && a != (int)0x80020139 && a != (int)0x80111102) { log_fail("AVCODEC module", 8, a); return 0; }
    int b = sceUtilityLoadModule(PSP_MODULE_AV_MP3);
    if (b < 0 && b != (int)0x80020139 && b != (int)0x80111102) { log_fail("MP3 module", 9, b); return 0; }
    int c = sceMp3InitResource();
    if (c < 0) { log_fail("sceMp3InitResource", 10, c); return 0; }
    ready = 1;
    return 1;
}

// The song is read whole into memory when it fits, so it keeps playing
// while USB mode gives the storage to the PC.
static unsigned char *whole;
static int whole_size;
static volatile int storage_busy;

// Songs read into memory just before USB mode, so the music goes on while
// the PC has the storage: the next few songs, in the order they will play.
// The music thread takes them one by one; the rest are freed after USB.
#define CACHE_MAX 4                 // ~15-20 min of music; more made USB slow to start
static struct { int idx, size; unsigned char *buf; } cache[CACHE_MAX];
static volatile int ncache, cache_ready;

static void cache_drop(void) {
    cache_ready = 0;
    for (int i = 0; i < ncache; i++) if (cache[i].buf) { free(cache[i].buf); cache[i].buf = NULL; }
    ncache = 0;
}

// The cached song after idx, or -1.
static int cache_after(int idx) {
    for (int i = 0; i + 1 < ncache; i++) if (cache[i].idx == idx) return cache[i + 1].idx;
    return -1;
}

// Takes the cached copy of song idx (the caller frees it), or NULL.
static unsigned char *cache_take(int idx, int *size) {
    for (int i = 0; i < ncache; i++)
        if (cache[i].idx == idx && cache[i].buf) {
            unsigned char *b = cache[i].buf;
            cache[i].buf = NULL; *size = cache[i].size;
            return b;
        }
    return NULL;
}

static int next_index(int i, int forward);

int player_cached(void) {
    int n = 0;
    for (int i = 0; i < ncache; i++) if (cache[i].buf) n++;
    return n;
}

// ---------- volume, tone and sleep timer ----------
static volatile int vol = 10, bass, treble;          // vol 0..10, tone -3..+3
static volatile unsigned long long sleep_at;          // system time (us), 0 = off
static volatile int sleep_min;
static float fade = 1;                                // 1 = full, falls to 0 at the sleep time

void player_set_volume(int v) { vol = v < 0 ? 0 : v > 10 ? 10 : v; }
int  player_volume(void) { return vol; }
void player_set_tone(int b, int t) {
    bass = b < -3 ? -3 : b > 3 ? 3 : b;
    treble = t < -3 ? -3 : t > 3 ? 3 : t;
}
int  player_bass(void) { return bass; }
int  player_treble(void) { return treble; }
void player_set_sleep(int minutes) {
    sleep_min = minutes;
    sleep_at = minutes > 0 ? sceKernelGetSystemTimeWide() + (unsigned long long)minutes * 60000000ULL : 0;
}
int  player_sleep_minutes(void) { return sleep_at ? sleep_min : 0; }
int  player_sleep_left(void) {
    if (!sleep_at) return 0;
    unsigned long long now = sceKernelGetSystemTimeWide();
    return now >= sleep_at ? 0 : (int)((sleep_at - now) / 1000000ULL);
}

// Volume, bass and treble on one block of 44.1 kHz stereo, and the slow
// fade when the sleep timer runs out (about 5 s). Returns 0 when the fade
// has reached silence: time to stop.
static int out_volume = PSP_AUDIO_VOLUME_MAX;         // what the audio chip gets for this block

static int shape(short *pcm, int frames) {
    static float low[2], mid[2];                      // filter memories
    int stop = 0;
    if (sleep_at && sceKernelGetSystemTimeWide() >= sleep_at) {
        fade -= frames / (44100.0f * 5);
        if (fade <= 0) { fade = 0; stop = 1; }
    }
    // Volume and the sleep fade are done by the PSP's audio chip (the volume
    // of the output call): scaling the samples ourselves made quiet music
    // sound rough, like a robot.
    float g = vol / 10.0f * fade;
    out_volume = (int)(PSP_AUDIO_VOLUME_MAX * g * g);  // squared: sounds even to the ear
    if (bass == 0 && treble == 0) return !stop;
    float gb = bass * 0.35f, gt = treble * 0.3f;
    // Boosting can clip, so the tone is mixed a little quieter
    float pre = 1.0f / (1.0f + (gb > 0 ? gb : 0) + (gt > 0 ? gt : 0) * 0.5f);
    for (int i = 0; i < frames; i++)
        for (int c = 0; c < 2; c++) {
            float x = pcm[i * 2 + c];
            low[c] += 0.035f * (x - low[c]);          // below ~250 Hz
            mid[c] += 0.45f * (x - mid[c]);           // the treble is what is above ~4 kHz
            float y = (x + gb * low[c] + gt * (x - mid[c])) * pre;
            pcm[i * 2 + c] = (short)(y > 32767 ? 32767 : y < -32768 ? -32768 : y);
        }
    return !stop;
}

void player_storage_busy(int busy) {
    storage_busy = busy;
    if (busy) cache_ready = 1;          // the songs read before are ready to use
}

int player_prefetch(void) {
    cache_drop();
    if (thread < 0 || cur < 0 || mode == PLAYER_REPEAT_ONE) return 0;
    enum { KEEP_FREE = 3 << 20 };       // room left for USB, menus and pictures
    int idx = upcoming, loaded = 0;
    for (int k = 0; k < CACHE_MAX && idx >= 0; k++) {
        SceUID fd = sceIoOpen(tracks[idx], PSP_O_RDONLY, 0);
        if (fd < 0) break;
        int size = sceIoLseek32(fd, 0, PSP_SEEK_END);
        unsigned char *b = size > 0 ? malloc(size) : NULL;
        void *spare = b ? malloc(KEEP_FREE) : NULL;      // does it still leave room?
        if (!spare) { if (b) free(b); sceIoClose(fd); break; }
        free(spare);
        sceIoLseek32(fd, 0, PSP_SEEK_SET);
        int ok = sceIoRead(fd, b, size) == size;
        sceIoClose(fd);
        if (!ok) { free(b); break; }
        cache[ncache].idx = idx; cache[ncache].size = size; cache[ncache].buf = b;
        ncache++; loaded++;
        idx = next_index(idx, 1);
    }
    return loaded;
}
int  player_in_memory(void) { return whole != NULL; }

static int fill(SceUID fd, int h) {
    SceUChar8 *dst; SceInt32 want, pos;
    if (sceMp3GetInfoToAddStreamData(h, &dst, &want, &pos) < 0) return -1;
    if (whole) {
        int n = pos < whole_size ? whole_size - pos : 0;
        if (n > want) n = want;
        memcpy(dst, whole + pos, n);
        return sceMp3NotifyAddStreamData(h, n);
    }
    if (sceIoLseek32(fd, pos, PSP_SEEK_SET) < 0) return -1;
    int n = sceIoRead(fd, dst, want);
    if (n < 0) return -1;
    return sceMp3NotifyAddStreamData(h, n);
}

// Reads the ID3v2 tag (title, artist, album) and returns where the audio
// starts, so the decoder skips the tag.
static int read_tag(SceUID fd) {
    static unsigned char head[8192];
    sceIoLseek32(fd, 0, PSP_SEEK_SET);
    int n = sceIoRead(fd, head, sizeof(head));
    if (n <= 0) { memset(&meta, 0, sizeof(meta)); return 0; }
    id3_parse(head, n, &meta);
    return id3_size(head, n);
}

static void update_levels(const short *pcm, int samples, int ch) {
    int per = samples / PLAYER_BANDS;
    if (per <= 0) return;
    for (int b = 0; b < PLAYER_BANDS; b++) {
        int peak = 0;
        for (int i = b * per; i < (b + 1) * per; i += 4) {
            int v = pcm[i * ch]; if (v < 0) v = -v;
            if (v > peak) peak = v;
        }
        int lv = peak >> 7;                         // 0..255
        int old = levels[b];
        levels[b] = lv > old ? lv : old - (old - lv) / 4;     // falls slowly
    }
}

// Plays one track. Returns 1 when it ended, 0 when stopped or skipped.
static int play_one(int idx) {
    const char *path = tracks[idx];
    SceUID fd = -1;
    int size, start;
    int csize;
    unsigned char *cached = storage_busy ? cache_take(idx, &csize) : NULL;
    if (cached) {                       // read before USB mode: no storage needed
        whole = cached; whole_size = size = csize;
        int n = size < 8192 ? size : 8192;
        id3_parse(whole, n, &meta);
        start = id3_size(whole, n);
    } else {
        // USB mode: the storage is the PC's; the next song waits for it
        while (storage_busy && !quit_flag && request < 0) sceKernelDelayThread(100000);
        if (quit_flag || request >= 0) return 0;
        fd = sceIoOpen(path, PSP_O_RDONLY, 0);
        if (fd < 0) { log_fail(path, 1, fd); return -1; }
        size = sceIoLseek32(fd, 0, PSP_SEEK_END);
        start = read_tag(fd);
        whole = malloc(size);
        if (whole) {
            sceIoLseek32(fd, 0, PSP_SEEK_SET);
            if (sceIoRead(fd, whole, size) == size) whole_size = size;
            else { free(whole); whole = NULL; }
        }
    }
    static unsigned char mp3buf[MP3_BUF] __attribute__((aligned(64)));
    static unsigned char pcmbuf[PCM_BUF] __attribute__((aligned(64)));
    SceMp3InitArg arg = { start, size, mp3buf, sizeof(mp3buf), pcmbuf, sizeof(pcmbuf) };
    int h = sceMp3ReserveMp3Handle(&arg);
    if (h < 0) { log_fail(path, 2, h); if (fd >= 0) sceIoClose(fd); if (whole) { free(whole); whole = NULL; } return -1; }
    int ended = -1, frames = 0, r;
    if ((r = fill(fd, h)) < 0) log_fail(path, 3, r);
    else if ((r = sceMp3Init(h)) < 0) log_fail(path, 4, r);
    else {
        int rate = sceMp3GetSamplingRate(h), ch = sceMp3GetMp3ChannelNum(h);
        int kbps = sceMp3GetBitRate(h);
        if (ch < 1) ch = 2;
        dur_sec = kbps > 0 ? (int)((long long)(size - start) * 8 / (kbps * 1000)) : 0;
        sceMp3SetLoopNum(h, 0);
        // Output on a normal audio channel, which always runs at 44.1 kHz.
        // (The PSP's SRC channel refused these files: code 0x80268002.)
        // Songs at other rates (48 kHz is common) are resampled on the way.
        // 4096 frames (~93 ms) per output: a slow read from the storage no
        // longer empties the queue, which was heard as crackles.
        enum { OUT_N = 4096 };
        static short out[OUT_N * 2] __attribute__((aligned(64)));
        int filled = 0;
        unsigned int step = rate > 0 ? (unsigned int)(((unsigned long long)rate << 16) / 44100) : 65536;
        enum { MAX_FRAME = 1152 };                    // samples in an MP3 frame
        static short hist[(MAX_FRAME + 3) * 2];       // 3 earlier samples + this frame, stereo
        memset(hist, 0, sizeof(hist));
        unsigned int phase = 3u << 16;                // 16.16 position in hist
        int och = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, OUT_N, PSP_AUDIO_FORMAT_STEREO);
        if (och < 0) log_fail(path, 5, och);
        else {
            while (!quit_flag && request < 0) {
                if (paused) { sceKernelDelayThread(20000); continue; }
                if (sceMp3CheckStreamDataNeeded(h) > 0 && fill(fd, h) < 0) break;
                short *pcm;
                int bytes = sceMp3Decode(h, &pcm);
                if (bytes <= 0) {                         // 0 or an error: the end
                    if (frames == 0) log_fail(path, 6, bytes);
                    break;
                }
                frames++;
                int n = bytes / (2 * ch);
                if (n > MAX_FRAME) n = MAX_FRAME;
                // The frame goes after the last 3 samples of the one before,
                // so the curve runs smoothly across frames. (The old code
                // held the last sample at every frame end: a small step
                // 38 times a second, heard as a faint buzz on 48 kHz songs.)
                for (int k = 0; k < n; k++) {
                    hist[(k + 3) * 2]     = pcm[k * ch];
                    hist[(k + 3) * 2 + 1] = pcm[k * ch + (ch > 1)];
                }
                int total = n + 3;
                while ((int)(phase >> 16) + 2 < total) {
                    int i = phase >> 16;
                    float t = (phase & 0xFFFF) / 65536.0f;
                    for (int c = 0; c < 2; c++) {             // 4-point (Catmull-Rom) curve
                        float y0 = hist[(i - 1) * 2 + c], y1 = hist[i * 2 + c];
                        float y2 = hist[(i + 1) * 2 + c], y3 = hist[(i + 2) * 2 + c];
                        float v = y1 + 0.5f * t * (y2 - y0 + t * (2 * y0 - 5 * y1 + 4 * y2 - y3
                                                    + t * (3 * (y1 - y2) + y3 - y0)));
                        out[filled * 2 + c] = (short)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
                    }
                    phase += step;
                    if (++filled == OUT_N) {
                        if (!shape(out, OUT_N)) { quit_flag = 1; break; }   // the sleep timer
                        update_levels(out, OUT_N, 2);
                        sceAudioOutputBlocking(och, out_volume, out);
                        filled = 0;
                        if (quit_flag || request >= 0) break;
                    }
                }
                memmove(hist, hist + n * 2, 3 * 2 * sizeof(short));    // keep the last 3
                phase -= (unsigned int)n << 16;
                pos_sec = sceMp3GetSumDecodedSample(h) / (rate > 0 ? rate : 44100);
            }
            if (filled > 0 && !quit_flag && request < 0) {    // the last bit of the song
                memset(out + filled * 2, 0, (OUT_N - filled) * 4);
                sceAudioOutputBlocking(och, out_volume, out);
            }
            ended = frames == 0 ? -1 : (!quit_flag && request < 0);
            while (sceAudioGetChannelRestLen(och) > 0) sceKernelDelayThread(1000);
            sceAudioChRelease(och);
        }
    }
    sceMp3ReleaseMp3Handle(h);
    if (fd >= 0) sceIoClose(fd);
    if (whole) { free(whole); whole = NULL; }
    memset((void *)levels, 0, sizeof(levels));
    return ended;
}

// A playlist (e.g. the favorite songs): when set, only these play.
static int plist[MAX_TRACKS], plist_n;

void player_set_playlist(const int *idx, int n) {
    plist_n = n < 0 ? 0 : n > MAX_TRACKS ? MAX_TRACKS : n;
    for (int k = 0; k < plist_n; k++) plist[k] = idx[k];
}

static int next_index(int i, int forward) {
    if (track_count <= 0) return -1;
    if (plist_n > 0) {
        int k = 0;
        while (k < plist_n && plist[k] != i) k++;
        if (mode == PLAYER_SHUFFLE && plist_n > 1) {
            int r;
            do r = plist[rand() % plist_n]; while (r == i);
            return r;
        }
        if (k == plist_n) return plist[0];          // not in the list: start it
        int n = k + (forward ? 1 : -1);
        if (n >= plist_n) return mode == PLAYER_NORMAL ? -1 : plist[0];
        if (n < 0) n = plist_n - 1;
        return plist[n];
    }
    if (mode == PLAYER_SHUFFLE && track_count > 1) {
        int r;
        do r = rand() % track_count; while (r == i);
        return r;
    }
    int n = i + (forward ? 1 : -1);
    if (n >= track_count) return mode == PLAYER_NORMAL ? -1 : 0;
    if (n < 0) n = track_count - 1;
    return n;
}

static int thread_main(SceSize args, void *argp) {
    (void)args; (void)argp;
    int fails = 0;
    while (!quit_flag && cur >= 0) {
        pos_sec = 0; dur_sec = 0;
        if (cache_ready && !storage_busy) cache_drop();     // USB is off again
        int planned = cache_ready ? cache_after(cur) : -1;  // keep to the songs read for USB
        upcoming = planned >= 0 ? planned : next_index(cur, 1);
        int ended = play_one(cur);
        if (ended < 0 && request < 0 && !quit_flag && ++fails >= 3) break;   // something is wrong: do not race through the list
        if (ended > 0) fails = 0;
        if (quit_flag) break;
        if (request >= 0) { cur = request; request = -1; paused = 0; continue; }
        if (ended) cur = mode == PLAYER_REPEAT_ONE ? cur : upcoming;
    }
    cur = -1;
    if (sleep_at && fade <= 0) { sleep_at = 0; fade = 1; }    // the timer did its job
    return 0;
}

// ---------- control ----------
void player_stop(void) {
    if (thread >= 0) {
        quit_flag = 1;
        paused = 0;
        sceKernelWaitThreadEnd(thread, NULL);
        sceKernelDeleteThread(thread);
        thread = -1;
    }
    cur = -1; request = -1; paused = 0; pos_sec = dur_sec = 0;
    cache_drop();
}

int player_play(int i) {
    last_err = last_stage = 0;
    if (i < 0 || i >= track_count) return -1;
    if (thread >= 0 && cur >= 0) { request = i; paused = 0; return 0; }
    player_stop();
    if (!load_modules()) return -2;
    quit_flag = 0; request = -1; paused = 0; cur = i; fade = 1;
    srand(sceKernelGetSystemTimeLow());
    thread = sceKernelCreateThread("nya_music", thread_main, 0x12, 0x8000, 0, NULL);
    if (thread < 0) { log_fail("music thread", 11, thread); cur = -1; return -3; }
    sceKernelStartThread(thread, 0, NULL);
    return 0;
}

void player_skip(int forward) {
    if (cur < 0) return;
    int n = forward && upcoming >= 0 && mode != PLAYER_REPEAT_ONE ? upcoming : next_index(cur, forward);
    if (n < 0) n = 0;
    player_play(n);
}

void player_pause(void) { if (cur >= 0) paused = !paused; }
int  player_current(void) { return thread >= 0 ? cur : -1; }
int  player_paused(void) { return paused; }
int  player_active(void) { return thread >= 0 && cur >= 0; }
void player_time(int *pos, int *dur) { *pos = pos_sec; *dur = dur_sec; }
int  player_mode(void) { return mode; }
void player_set_mode(int m) { mode = m % PLAYER_MODES; }
int  player_error(int *stage) { *stage = last_stage; return last_err; }
const Id3Info *player_meta(void) { return &meta; }
int  player_upcoming(void) { return player_current() >= 0 ? (mode == PLAYER_REPEAT_ONE ? cur : upcoming) : -1; }
int  player_level(int band) { return band >= 0 && band < PLAYER_BANDS ? levels[band] : 0; }
