// Game page: copy or move a game between internal storage and the Memory
// Stick, with a progress bar, cancel, and a size check.
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspiofilemgr.h>
#include <psprtc.h>
#include <psppower.h>
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>
#include "ui.h"
#include "lang.h"
#include "config.h"
#include "fsutil.h"
#include "app.h"
#include "games_int.h"

#define printf pspDebugScreenPrintf
#define COPY_BUF_SIZE (256 * 1024)     // allocated only while a copy runs

static void draw_copy_progress(unsigned long long done, unsigned long long total) {
    int pct = total ? (int)(done * 100 / total) : 0;
    char s[32];
    snprintf(s, sizeof(s), "%u / %u MB", (unsigned)(done >> 20), (unsigned)(total >> 20));
    ui_bar(2, 10, L("Copying", "Menyalin"), pct, s, 1);
}

// Copies src to dst through dst.part with a progress bar; O cancels.
// Returns 0, 1 if cancelled, <0 on error. A failed or cancelled copy leaves
// no file behind.
static int copy_with_progress(const char *src, const char *dst, unsigned long long total) {
    char part[PATH_LEN + 8];
    snprintf(part, sizeof(part), "%s.part", dst);
    SceUID in = sceIoOpen(src, PSP_O_RDONLY, 0);
    if (in < 0) return -1;
    SceUID out = sceIoOpen(part, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
    if (out < 0) { sceIoClose(in); return -2; }
    unsigned char *copy_buf = memalign(64, COPY_BUF_SIZE);
    if (!copy_buf) { sceIoClose(in); sceIoClose(out); sceIoRemove(part); return -6; }
    unsigned long long done = 0;
    int r = 0, step = 0, n;
    while ((n = sceIoRead(in, copy_buf, COPY_BUF_SIZE)) > 0) {
        if (sceIoWrite(out, copy_buf, n) != n) { r = -3; break; }
        done += n;
        if (++step % 8 == 0) {
            draw_copy_progress(done, total);
            SceCtrlData pad;
            sceCtrlPeekBufferPositive(&pad, 1);
            if (pad.Buttons & PSP_CTRL_CIRCLE) { r = 1; break; }
        }
    }
    if (n < 0) r = -4;
    free(copy_buf);
    sceIoClose(in);
    sceIoClose(out);
    if (r == 0 && done != total) r = -5;                // short copy: never keep it
    if (r == 0) {
        SceIoStat st;
        memset(&st, 0, sizeof(st));
        if (sceIoGetstat(part, &st) < 0 || (unsigned long long)st.st_size != total) r = -6;
    }
    if (r == 0 && sceIoRename(part, dst) < 0) r = -7;
    if (r != 0) sceIoRemove(part);
    else draw_copy_progress(done, total);
    return r;
}

UiNote transfer_game(const Game *g, int move, int *changed) {
    *changed = 0;
    if (usb_is_on()) return USB_ON_NOTE;
    if (!ms_ok()) return NOTE(NOTE_WARN, L("Memory Stick not found: reinsert the M2.", "Memory Stick tak terbaca: cek kartu M2."));
    const char *to = g->internal ? "ms0:" : "ef0:";
    u32 t = 0, f = 0;
    unsigned long long need_mb = (g->size >> 20) + 16;
    if (storage_mb(to, &t, &f) < 0 || f < need_mb) {
        static char msg[96];
        snprintf(msg, sizeof(msg), L("Not enough space: needs %u MB, %u MB free.", "Ruang kurang: perlu %u MB, sisa %u MB."),
                 (unsigned)need_mb, (unsigned)f);
        return NOTE(NOTE_WARN, msg);
    }
    if (!scePowerIsPowerOnline() && scePowerGetBatteryLifePercent() < 20)
        return NOTE(NOTE_WARN, L("Battery under 20%: charge it before copying.", "Baterai di bawah 20%: cas dulu sebelum menyalin."));

    char dir[PATH_LEN], dst[PATH_LEN];
    snprintf(dir, sizeof(dir), "%s/ISO", to);
    sceIoMkdir(dir, 0777);
    if (g->folder[0]) {
        snprintf(dir, sizeof(dir), "%s/ISO/%s", to, g->folder);
        sceIoMkdir(dir, 0777);
    }
    const char *file = strrchr(g->path, '/');
    snprintf(dst, sizeof(dst), "%s/%s", dir, file ? file + 1 : g->path);
    if (fs_exists(dst)) {
        static char msg[64];
        snprintf(msg, sizeof(msg), L("The %s already has this game.", "%s sudah punya game ini."),
                 g->internal ? "Memory Stick" : L("internal storage", "Memori internal"));
        return NOTE(NOTE_WARN, msg);
    }

    const char *title = move ? L("Move game", "Pindahkan game") : L("Copy game", "Salin game");
    const char *where = g->internal ? "Memory Stick" : L("internal storage", "memori internal");
    static char line[96];
    snprintf(line, sizeof(line), move ? L("Move this game to the %s?", "Pindahkan game ini ke %s?")
                                      : L("Copy this game to the %s?", "Salin game ini ke %s?"), where);
    if (!ask(title, line, g->name,
             move ? L("The original is deleted only after the copy is checked.",
                      "File asli dihapus hanya setelah salinan dicek.")
                  : L("The copy is checked by size when it is done.", "Salinan dicek ukurannya setelah selesai."),
             move ? L("move", "pindah") : L("copy", "salin")))
        return NO_NOTE;

    ui_header(title);
    ui_color(COL_ACCENT2, COL_BG); printf(" %.60s\n", g->name);
    ui_color(COL_DIM, COL_BG);     printf(" -> %.60s\n", dst);
    ui_footer(L("O cancel   (keep the PSP on)", "O batal   (jangan matikan PSP)"));
    int r = copy_with_progress(g->path, dst, g->size);
    if (r == 1) return NOTE(NOTE_INFO, L("Cancelled. Nothing was changed.", "Dibatalkan. Tidak ada yang berubah."));
    if (r < 0) {
        static char msg[96];
        snprintf(msg, sizeof(msg), L("Copy failed (%d). Check the M2 and free space. The original is untouched.", "Gagal menyalin (%d). Cek M2 dan ruang kosong. File asli aman."), r);
        return NOTE(NOTE_ERROR, msg);
    }
    *changed = 1;
    if (!move) return NOTE(NOTE_OK, L("Copied and checked.", "Tersalin dan sudah dicek."));
    if (sceIoRemove(g->path) < 0)
        return NOTE(NOTE_WARN, L("Copied, but the original could not be deleted. Delete it in Files.", "Tersalin, tapi file asli gagal dihapus. Hapus lewat Files."));
    if (cfg_rename_path(g->path, dst) > 0) cfg_save();     // keep recent, pin and play count
    return NOTE(NOTE_OK, L("Moved and checked.", "Dipindah dan sudah dicek."));
}
