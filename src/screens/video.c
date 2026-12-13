// Video: the UMD Video ISOs in ISO/VIDEO (internal storage and Memory Stick).
// NyaLauncy does not play them itself: like ARK's own XMB entry for them
// (VSHControl/src/virtual_mp4.c, launch_umdvideo_mount), the ISO is put in
// the virtual UMD drive and the PSP goes to the XMB, where Sony's player
// plays it from the Video column with chapters and resume.
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspiofilemgr.h>
#include <psppower.h>
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>
#include "app.h"
#include "ui.h"
#include "player.h"
#include "lang.h"
#include "sctrl.h"
#include "sound.h"
#include "isoinfo_core.h"
#include "icon.h"
#include "fsutil.h"

#define printf ui_printf

#define MAX_VIDEOS 64
#define LIST_ROWS  UI_LIST_ROWS

typedef struct {
    char name[64];          // title from UMD_VIDEO/PARAM.SFO, or the file name
    char path[256];
    int  internal;
    int  ok;                // it really is a UMD Video (has UMD_VIDEO/PLAYLIST.UMD)
    unsigned long long size;
} Video;

static Video videos[MAX_VIDEOS];
static int video_count;

static int psp_read(void *ctx, unsigned int off, void *buf, unsigned int len) {
    SceUID fd = *(SceUID *)ctx;
    if (sceIoLseek32(fd, off, PSP_SEEK_SET) != (int)off) return -1;
    return sceIoRead(fd, buf, len);
}

static void scan_dir(const char *dir, int internal) {
    SceUID d = sceIoDopen(dir);
    if (d < 0) return;
    SceIoDirent e;
    memset(&e, 0, sizeof(e));
    while (sceIoDread(d, &e) > 0 && video_count < MAX_VIDEOS) {
        const char *dot = strrchr(e.d_name, '.');
        if (!FIO_S_ISDIR(e.d_stat.st_mode) && e.d_name[0] != '.' && dot && !strcasecmp(dot, ".ISO")) {
            Video *v = &videos[video_count];
            memset(v, 0, sizeof(*v));
            snprintf(v->path, sizeof(v->path), "%s/%s", dir, e.d_name);
            snprintf(v->name, sizeof(v->name), "%.*s", (int)(dot - e.d_name), e.d_name);
            v->internal = internal;
            v->size = (unsigned long long)e.d_stat.st_size;
            SceUID fd = sceIoOpen(v->path, PSP_O_RDONLY, 0);
            if (fd >= 0) {
                char title[128] = "";
                v->ok = iso_video_info(psp_read, &fd, title, sizeof(title));
                sceIoClose(fd);
                text_ascii(title);
                if (strlen(title) >= 2) snprintf(v->name, sizeof(v->name), "%s", title);
            }
            video_count++;
        }
        memset(&e, 0, sizeof(e));
    }
    sceIoDclose(d);
}

static int video_cmp(const void *a, const void *b) {
    return strcasecmp(((const Video *)a)->name, ((const Video *)b)->name);
}

static void scan_videos(void) {
    video_count = 0;
    scan_dir("ef0:/ISO/VIDEO", 1);
    if (!ms0_is_alias()) scan_dir("ms0:/ISO/VIDEO", 0);
    qsort(videos, video_count, sizeof(Video), video_cmp);
}

// Puts the ISO in the virtual UMD drive and leaves to the XMB.
// Only returns if that failed.
// With "Boot into NyaLauncy" on, ARK has no XMB to go back to without a
// restart, and a restart empties the virtual UMD drive (ARK's own menu
// does not mount videos in that mode either). So the PSP restarts once
// into the XMB, where ARK lists ISO/VIDEO in the Video column itself.
static int watch_after_restart(const Video *v) {
    int r = bootmode_pause();
    if (r < 0) return r;
    ui_header("Video");
    ui_color(COL_TEXT, COL_BG);
    printf(L("\n The PSP restarts once into the XMB.\n\n", "\n PSP restart sekali ke XMB.\n\n"));
    printf(L(" Then open:  Video > %s\n\n", " Lalu buka:  Video > %s\n\n"), v->name);
    ui_color(COL_DIM, COL_BG);
    printf(L(" While the movie is in the drive, the XMB hides\n the internal storage. To come back to NyaLauncy:\n",
             " Selama film ada di drive, XMB menyembunyikan\n memori internal. Untuk kembali ke NyaLauncy:\n"));
    printf(L(" hold POWER up until the PSP is off (not the\n SELECT menu), turn it on,\n then open Game > System Storage > NyaLauncy once.\n\n",
             " tahan POWER ke atas sampai PSP mati (bukan menu\n SELECT), nyalakan lagi,\n lalu buka Game > System Storage > NyaLauncy sekali.\n\n"));
    ui_color(COL_TEXT, COL_BG);
    printf(L(" X restart   O cancel\n", " X restart   O batal\n"));
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & PSP_CTRL_CROSS) { scePowerRequestColdReset(0); return 0; }
        if (p & PSP_CTRL_CIRCLE) { bootmode_resume_if_paused(); return 1; }
        sceDisplayWaitVblankStart();
    }
}

static int watch(const Video *v) {
    player_stop();
    if (bootmode_is_on()) return watch_after_restart(v);
    sctrlSESetUmdFile((char *)v->path);
    sctrlSESetBootConfFileIndex(MODE_VSHUMD);
    sctrlSESetDiscType(DISC_TYPE_VIDEO);
    return sctrlKernelExitVSH(NULL);
}

void video_screen(void) {
    ui_header("Video");
    ui_color(COL_DIM, COL_BG);
    printf(L("Looking for videos...\n", "Mencari video...\n"));
    scan_videos();
    UiList list = { 0, 0 };
    UiNote note = NO_NOTE;
    int dirty = 1, armed = -1;

    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) dirty = 1;
        if (p & PSP_CTRL_CIRCLE) return;
        if (video_count > 0 && ui_list_input(&list, p, video_count, LIST_ROWS)) { armed = -1; note = NO_NOTE; dirty = 1; }
        if (p & PSP_CTRL_TRIANGLE) { scan_videos(); list.sel = list.top = 0; armed = -1; note = NO_NOTE; dirty = 1; }
        if (video_count > 0 && (p & PSP_CTRL_CROSS)) {
            const Video *v = &videos[list.sel];
            dirty = 1;
            if (usb_is_on()) {
                // Never leave while USB is on: the PC may still be copying.
                note = NOTE(NOTE_WARN, L("USB is on: wait for the PC to finish, then hold L+R.", "USB menyala: tunggu PC selesai, lalu tahan L+R."));
                sound_play(SND_ERROR);
            } else if (!v->ok) {
                note = NOTE(NOTE_WARN, L("Not a UMD Video ISO (no UMD_VIDEO folder).", "Bukan ISO UMD Video (tak ada folder UMD_VIDEO)."));
                sound_play(SND_ERROR);
            } else if (armed != list.sel) {
                armed = list.sel;   // a second press, so a stray one never leaves NyaLauncy
                static char ask[96];
                snprintf(ask, sizeof(ask), L("Watch %.36s in the XMB? Press X again.", "Tonton %.36s di XMB? Tekan X lagi."), v->name);
                note = NOTE(NOTE_INFO, ask);
            } else {
                ui_header("Video");
                ui_color(COL_TEXT, COL_BG);
                printf(L("\n Opening %s in the XMB...\n\n", "\n Membuka %s di XMB...\n\n"), v->name);
                ui_color(COL_DIM, COL_BG);
                printf(L(" It is in the Video column, as a UMD.\n", " Ada di kolom Video, sebagai UMD.\n"));
                int r = watch(v);
                if (r < 0) show_failure(L("Opening the video", "Membuka video"), r);   // only reached if it failed
                armed = -1;
                note = NO_NOTE;
            }
        }

        if (dirty) {
            dirty = 0;
            ui_list_scroll(&list, video_count, LIST_ROWS);
            char title[32];
            snprintf(title, sizeof(title), "Video (%d)", video_count);
            ui_header(title);
            if (video_count == 0) {
                ui_color(COL_TEXT, COL_BG);
                printf(L(" No UMD Video ISOs found.\n\n", " Tidak ada ISO UMD Video.\n\n"));
                ui_color(COL_DIM, COL_BG);
                printf(L(" Put them in ISO/VIDEO on the internal\n storage or the Memory Stick.\n",
                         " Taruh di ISO/VIDEO di memori internal\n atau Memory Stick.\n"));
            } else {
                for (int i = list.top; i < video_count && i < list.top + LIST_ROWS; i++)
                    ui_item(i == list.sel, "[%s] %.34s", videos[i].internal ? "INT" : "MS ", videos[i].name);
                const Video *v = &videos[list.sel];
                icon_load(PIC_ICON0, v->path);
                icon_draw(PIC_ICON0, 480 - 144 - 10, 8 * UI_ROW_CONTENT + 4, 144, 80);
                pspDebugScreenSetXY(1, UI_ROW_DETAIL);
                ui_color(COL_DIM, COL_BG);
                char line[80];
                snprintf(line, sizeof(line), "%s   %llu MB%s", v->path, v->size >> 20,
                         v->ok ? "" : L("   (not a UMD Video)", "   (bukan UMD Video)"));
                printf("%-*.*s", UI_TEXT_W, UI_TEXT_W, line);
                ui_color(COL_TEXT, COL_BG);
            }
            if (note.kind != NOTE_NONE) ui_note(note);
            ui_footer(L("X watch in the XMB   /\\ rescan   O back",
                        "X tonton di XMB   /\\ pindai   O kembali"));
        }
        sceDisplayWaitVblankStart();
    }
}
