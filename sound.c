// Chiptune sound effects. Each sound is a short list of notes: a waveform,
// a start and end pitch (a slide), a length and a volume. They are rendered
// into 16-bit mono samples on a background thread, so the menu never waits.
#include <pspkernel.h>
#include <pspaudio.h>
#include <string.h>
#include "sound.h"
#include "config.h"

#define RATE     44100
#define CHUNK    512                    // samples per output call (~12 ms)
#define MAX_NOTES 4

enum { WAVE_SQUARE, WAVE_TRIANGLE };

typedef struct {
    int wave;
    int hz_from, hz_to;                 // pitch slides from -> to
    int ms;
    int vol;                            // 0..100
    int vibrato;                        // 1 = wobble the pitch (for Nya)
} Note;

typedef struct { int count; Note notes[MAX_NOTES]; } Sound;

static const Sound sounds[SND_COUNT] = {
    [SND_MOVE]  = { 1, { { WAVE_SQUARE,   1800, 1800,  12, 18, 0 } } },
    [SND_OK]    = { 2, { { WAVE_SQUARE,    988,  988,  45, 30, 0 },
                         { WAVE_SQUARE,   1319, 1319,  70, 30, 0 } } },
    [SND_BACK]  = { 2, { { WAVE_SQUARE,   1319, 1319,  40, 26, 0 },
                         { WAVE_SQUARE,    880,  880,  60, 26, 0 } } },
    [SND_ERROR] = { 2, { { WAVE_SQUARE,    196,  196,  90, 32, 0 },
                         { WAVE_SQUARE,    147,  147, 140, 32, 0 } } },
    // "mrr-EOW": a short rise, then a falling slide with a little wobble
    [SND_MEOW]  = { 3, { { WAVE_TRIANGLE,  520,  760,  70, 70, 0 },
                         { WAVE_TRIANGLE,  760,  900, 110, 80, 1 },
                         { WAVE_TRIANGLE,  900,  480, 190, 70, 1 } } },
};

static volatile int requested = -1;     // sound waiting to start, -1 = none
static SceUID wake_sema = -1;
static int channel = -1;

// Renders one sound into the output, a chunk at a time. Returns early if a
// new sound was requested, so it can start right away.
static void render(const Sound *s) {
    static short buf[CHUNK];
    unsigned int phase = 0;             // 16.16 fixed point, one cycle = 1<<16
    for (int n = 0; n < s->count; n++) {
        const Note *nt = &s->notes[n];
        int total = RATE * nt->ms / 1000;
        int amp = 32767 * nt->vol / 100 / 2;
        for (int done = 0; done < total; ) {
            if (requested >= 0) return;
            int len = total - done < CHUNK ? total - done : CHUNK;
            for (int i = 0; i < len; i++, done++) {
                int hz = nt->hz_from + (nt->hz_to - nt->hz_from) * done / total;
                if (nt->vibrato) hz += ((done / 900) & 1) ? 25 : -25;
                phase += (unsigned int)(((long long)hz << 16) / RATE);
                unsigned int p = phase & 0xFFFF;
                int v;
                if (nt->wave == WAVE_SQUARE) v = p < 0x8000 ? amp : -amp;
                else v = p < 0x8000 ? -amp + (int)((long long)amp * 2 * p / 0x8000)
                                    : amp - (int)((long long)amp * 2 * (p - 0x8000) / 0x8000);
                // short fade at both ends of a note to avoid clicks
                int edge = RATE / 500;
                if (done < edge) v = v * done / edge;
                if (total - done < edge) v = v * (total - done) / edge;
                buf[i] = (short)v;
            }
            for (int i = len; i < CHUNK; i++) buf[i] = 0;
            sceAudioOutputBlocking(channel, PSP_AUDIO_VOLUME_MAX, buf);
        }
    }
}

static int sound_thread(SceSize args, void *argp) {
    (void)args; (void)argp;
    while (1) {
        sceKernelWaitSema(wake_sema, 1, NULL);
        while (requested >= 0) {
            int id = requested;
            requested = -1;
            render(&sounds[id]);
        }
    }
    return 0;
}

void sound_init(void) {
    if (channel >= 0) return;
    channel = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, CHUNK, PSP_AUDIO_FORMAT_MONO);
    if (channel < 0) return;            // no sound, the launcher still works
    wake_sema = sceKernelCreateSema("nya_snd", 0, 0, 1, NULL);
    SceUID th = sceKernelCreateThread("nya_snd", sound_thread, 0x12, 0x4000, 0, NULL);
    if (wake_sema < 0 || th < 0) { channel = -1; return; }
    sceKernelStartThread(th, 0, NULL);
}

void sound_play(int id) {
    if (!g_sound || channel < 0 || id < 0 || id >= SND_COUNT) return;
    requested = id;
    sceKernelSignalSema(wake_sema, 1);
}
