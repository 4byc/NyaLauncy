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
#include "crc32_core.h"
#include "work.h"

#define printf ui_printf
#define COPY_BUF_SIZE (256 * 1024)     // allocated only while a copy runs

static void draw_progress(const char *label, unsigned long long done, unsigned long long total) {
    int pct = total ? (int)(done * 100 / total) : 0;
    char s[32];
    snprintf(s, sizeof(s), "%u / %u MB", (unsigned)(done >> 20), (unsigned)(total >> 20));
    work_bar(label, pct, s);
}

static int cancel_pressed(void) {
    SceCtrlData pad;
    sceCtrlPeekBufferPositive(&pad, 1);
    return (pad.Buttons & PSP_CTRL_CIRCLE) != 0;
}

// Reads path back and compares its CRC with want. Returns 0 if it
// matches, 1 if cancelled, <0 on a read error or a mismatch.
static int check_copy(const char *path, unsigned char *buf, unsigned long long total, unsigned int want) {
    SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0);
    if (fd < 0) return -10;
    unsigned int crc = 0;
    unsigned long long done = 0;
    int r = 0, step = 0, n;
    work_kind(WORK_CHECK);
    while ((n = sceIoRead(fd, buf, COPY_BUF_SIZE)) > 0) {
        crc = crc32_update(crc, buf, n);
        done += n;
        work_tick();
        if (++step % 8 == 0) {
            draw_progress(L("Checking", "Mengecek"), done, total);
            if (cancel_pressed()) { r = 1; break; }
        }
    }
    if (n < 0) r = -10;
    sceIoClose(fd);
    if (r == 0 && (done != total || crc != want)) r = -9;
    return r;
}

// Copies src to dst through dst.part with a progress bar; O cancels. The
// copy is then read back and its CRC compared with the original's.
// Returns 0, 1 if cancelled, <0 on error (-9: the copy does not match).
// A failed or cancelled copy leaves no file behind.
static int copy_with_progress(const char *src, const char *dst, unsigned long long total) {
    char part[PATH_LEN + 8];
    snprintf(part, sizeof(part), "%s.part", dst);
    SceUID in = sceIoOpen(src, PSP_O_RDONLY, 0);
    if (in < 0) return -1;
    SceUID out = sceIoOpen(part, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
    if (out < 0) { sceIoClose(in); return -2; }
    unsigned char *copy_buf = memalign(64, COPY_BUF_SIZE);
    if (!copy_buf) { sceIoClose(in); sceIoClose(out); sceIoRemove(part); return -8; }
    unsigned long long done = 0;
    unsigned int crc = 0;
    int r = 0, step = 0, n;
    while ((n = sceIoRead(in, copy_buf, COPY_BUF_SIZE)) > 0) {
        crc = crc32_update(crc, copy_buf, n);
        if (sceIoWrite(out, copy_buf, n) != n) { r = -3; break; }
        done += n;
        work_tick();
        if (++step % 8 == 0) {
            draw_progress(L("Copying", "Menyalin"), done, total);
            if (cancel_pressed()) { r = 1; break; }
        }
    }
    if (n < 0) r = -4;
    sceIoClose(in);
    sceIoClose(out);
    if (r == 0 && done != total) r = -5;                // short copy: never keep it
    if (r == 0) {
        SceIoStat st;
        memset(&st, 0, sizeof(st));
        if (sceIoGetstat(part, &st) < 0 || (unsigned long long)st.st_size != total) r = -6;
    }
    if (r == 0) r = check_copy(part, copy_buf, total, crc);
    free(copy_buf);
    if (r == 0 && sceIoRename(part, dst) < 0) r = -7;
    if (r != 0) sceIoRemove(part);
    else draw_progress(L("Checked", "Dicek"), done, total);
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
    if (BATTERY_LOW()) return BATTERY_LOW_NOTE;

    char dir[PATH_LEN], dst[PATH_LEN];
    // A PS1 game is a whole folder, PSP/GAME/<name>/ (EBOOT.PBP plus its
    // memory card files); an ISO is one file inside ISO/ (or a sub-folder).
    char src_dir[PATH_LEN] = "", dst_dir[PATH_LEN] = "";
    if (g->ps1) {
        snprintf(src_dir, sizeof(src_dir), "%s", g->path);
        char *slash = strrchr(src_dir, '/');
        if (!slash) return NOTE(NOTE_ERROR, L("Unexpected game path.", "Lokasi game tidak dikenal."));
        *slash = '\0';
        const char *name = strrchr(src_dir, '/');
        snprintf(dst_dir, sizeof(dst_dir), "%s/PSP/GAME/%s", to, name ? name + 1 : src_dir);
        snprintf(dst, sizeof(dst), "%s/EBOOT.PBP", dst_dir);
    } else {
        snprintf(dir, sizeof(dir), "%s/ISO", to);
        sceIoMkdir(dir, 0777);
        if (g->folder[0]) {
            snprintf(dir, sizeof(dir), "%s/ISO/%s", to, g->folder);
            sceIoMkdir(dir, 0777);
        }
        const char *file = strrchr(g->path, '/');
        snprintf(dst, sizeof(dst), "%s/%s", dir, file ? file + 1 : g->path);
    }
    if (fs_exists(g->ps1 ? dst_dir : dst)) {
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
                  : L("The copy is read back and checked when it is done.", "Salinan dibaca ulang dan dicek setelah selesai."),
             move ? L("move", "pindah") : L("copy", "salin")))
        return NO_NOTE;

    work_begin(title, g->name, WORK_COPY, g->internal ? "INT" : "MS", g->internal ? "MS" : "INT");
    ui_footer(L("O cancel   (keep the PSP on)", "O batal   (jangan matikan PSP)"));
    if (g->ps1) {
        snprintf(dir, sizeof(dir), "%s/PSP", to);       sceIoMkdir(dir, 0777);
        snprintf(dir, sizeof(dir), "%s/PSP/GAME", to);  sceIoMkdir(dir, 0777);
        if (sceIoMkdir(dst_dir, 0777) < 0)
            return work_done(NOTE(NOTE_ERROR, L("Could not make the game's folder.", "Folder game gagal dibuat.")));
    }
    int r = copy_with_progress(g->path, dst, g->size);
    if (g->ps1 && r == 0) {
        // The rest of the folder: memory cards and other small files
        SceUID d = sceIoDopen(src_dir);
        if (d < 0) r = -8;
        else {
            SceIoDirent e;
            memset(&e, 0, sizeof(e));
            while (r == 0 && sceIoDread(d, &e) > 0) {
                if (e.d_name[0] != '.' && strcasecmp(e.d_name, "EBOOT.PBP") != 0) {
                    char a[PATH_LEN], b[PATH_LEN];
                    snprintf(a, sizeof(a), "%s/%s", src_dir, e.d_name);
                    snprintf(b, sizeof(b), "%s/%s", dst_dir, e.d_name);
                    if (fs_copy_tree(a, b, NULL) < 0) r = -8;
                }
                memset(&e, 0, sizeof(e));
            }
            sceIoDclose(d);
        }
    }
    if (g->ps1 && r != 0) fs_delete_tree(dst_dir, NULL);  // never leave half a game behind
    if (r == 1) return work_done(NOTE(NOTE_INFO, L("Cancelled. Nothing was changed.", "Dibatalkan. Tidak ada yang berubah.")));
    if (r == -9) return work_done(NOTE(NOTE_ERROR, L("Copy did not match the original; removed. Original is safe.",
                                                     "Salinan beda dengan aslinya, dihapus. File asli aman.")));
    if (r < 0) {
        static char msg[96];
        snprintf(msg, sizeof(msg), L("Copy failed (%d). Check the M2 and free space. The original is untouched.", "Gagal menyalin (%d). Cek M2 dan ruang kosong. File asli aman."), r);
        return work_done(NOTE(NOTE_ERROR, msg));
    }
    *changed = 1;
    if (!move) return work_done(NOTE(NOTE_OK, L("Copied and checked.", "Tersalin dan sudah dicek.")));
    if (g->ps1 ? fs_delete_tree(src_dir, NULL) < 0 : sceIoRemove(g->path) < 0)
        return work_done(NOTE(NOTE_WARN, L("Copied, but the original could not be deleted. Delete it in Files.", "Tersalin, tapi file asli gagal dihapus. Hapus lewat Files.")));
    if (cfg_rename_path(g->path, dst) > 0) cfg_save();     // keep recent, pin and play count
    return work_done(NOTE(NOTE_OK, L("Moved and checked.", "Dipindah dan sudah dicek.")));
}
