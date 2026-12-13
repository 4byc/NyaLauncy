// Homebrew: everything in PSP/GAME with an EBOOT.PBP - homebrew and PSN
// games. PS1 games (POPS) are listed in Games instead. The type and title come from the PARAM.SFO
// inside the EBOOT. Launching follows ARK-4 extras/menus/arkMenu/src/eboot.cpp
// (executeHomebrew, executePOPS, executePSN).
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspiofilemgr.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "app.h"
#include "ui.h"
#include "player.h"
#include "lang.h"
#include "sctrl.h"
#include "fsutil.h"
#include "isoinfo_core.h"
#include "icon.h"

#define printf ui_printf

#define MAX_APPS 128
#define LIST_ROWS UI_LIST_ROWS

enum { APP_HOMEBREW, APP_PS1, APP_PSN };

typedef struct {
    char name[64];              // title from PARAM.SFO, or the folder name
    char path[APP_PATH_LEN];    // full path to EBOOT.PBP
    int  internal;              // 1 = found via ef0:, 0 = found via ms0:
    int  type;                  // APP_*
} App;

static App apps[MAX_APPS];
static int app_count = 0;

static int psp_read(void *ctx, unsigned int off, void *buf, unsigned int len) {
    SceUID fd = *(SceUID *)ctx;
    if (sceIoLseek32(fd, off, PSP_SEEK_SET) != (int)off) return -1;
    return sceIoRead(fd, buf, len);
}

static void read_pbp_info(App *a) {
    SceUID fd = sceIoOpen(a->path, PSP_O_RDONLY, 0);
    if (fd < 0) return;
    char title[128], cat[8];
    if (pbp_get_info(psp_read, &fd, title, sizeof(title), cat, sizeof(cat)) == 0) {
        text_ascii(title);
        if (strlen(title) >= 2) snprintf(a->name, sizeof(a->name), "%s", title);
        if (!strcmp(cat, "ME")) a->type = APP_PS1;
        else if (!strcmp(cat, "EG")) a->type = APP_PSN;
    }
    sceIoClose(fd);
}

static void scan_dir(const char *root, int internal, int with_info) {
    (void)with_info;            // every EBOOT is read: PS1 games are left out
    SceUID d = sceIoDopen(root);
    if (d < 0) return;
    SceIoDirent ent;
    memset(&ent, 0, sizeof(ent));
    while (sceIoDread(d, &ent) > 0 && app_count < MAX_APPS) {
        if (FIO_S_ISDIR(ent.d_stat.st_mode) && ent.d_name[0] != '.'
            && strcmp(ent.d_name, app_self_dir()) != 0) {
            App *a = &apps[app_count];
            memset(a, 0, sizeof(*a));
            snprintf(a->path, sizeof(a->path), "%s/%s/EBOOT.PBP", root, ent.d_name);
            if (fs_exists(a->path)) {
                snprintf(a->name, sizeof(a->name), "%s", ent.d_name);
                a->internal = internal;
                read_pbp_info(a);           // PS1 games are listed in Games
                if (a->type != APP_PS1) app_count++;
            }
        }
        memset(&ent, 0, sizeof(ent));
    }
    sceIoDclose(d);
}

static int app_cmp(const void *x, const void *y) {
    return strcasecmp(((const App *)x)->name, ((const App *)y)->name);
}

static void scan_apps(int with_info) {
    app_count = 0;
    scan_dir("ef0:/PSP/GAME", 1, with_info);       // PSP Go internal storage
    if (!ms0_is_alias())
        scan_dir("ms0:/PSP/GAME", 0, with_info);   // Memory Stick Micro (M2)
    if (with_info) qsort(apps, app_count, sizeof(App), app_cmp);
}

int homebrew_count(void) {
    scan_apps(0);               // counting only: no need to open every EBOOT
    return app_count;
}

static int launch(const App *a) {
    usb_disable();              // never hand USB mode over to another program
    int ef = !strncmp(a->path, "ef0", 3);
    player_stop();
    LoadExecParam param;
    memset(&param, 0, sizeof(param));
    param.size = sizeof(param);

    if (a->type == APP_PS1) {
        param.args = strlen(a->path) + 1;
        param.argp = (void *)a->path;
        param.key  = "pops";
        return sctrlKernelLoadExecVSHWithApitype(ef ? APITYPE_POPS_EF : APITYPE_POPS_MS, a->path, &param);
    }
    if (a->type == APP_PSN) {
        param.argp = (void *)UMD_EBOOT_BIN;
        param.args = strlen(UMD_EBOOT_BIN) + 1;
        param.key  = "umdemu";
        sctrlSESetBootConfFileIndex(MODE_UMD);      // PSN driver
        sctrlSESetUmdFile("");
        return sctrlKernelLoadExecVSHWithApitype(ef ? APITYPE_UMDEMU_EF1 : APITYPE_UMDEMU_MS1, a->path, &param);
    }
    param.args = strlen(a->path) + 1;
    param.argp = (void *)a->path;
    param.key  = "game";
    return sctrlKernelLoadExecVSHWithApitype(a->internal ? APITYPE_EF2 : APITYPE_MS2, a->path, &param);
}

static const char *app_tag(const App *a) {
    if (a->type == APP_PS1) return "PS1";
    if (a->type == APP_PSN) return "PSN";
    return a->internal ? "INT" : "MS ";
}

void homebrew_screen(void) {
    scan_apps(1);
    UiList list = { 0, 0 };
    int dirty = 1;

    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) dirty = 1;
        if (p & PSP_CTRL_CIRCLE) return;
        if (ui_list_input(&list, p, app_count, LIST_ROWS)) dirty = 1;
        if (app_count > 0 && (p & PSP_CTRL_CROSS) && usb_is_on()) {
            // Never start an app while USB is on: the PC may still be copying.
            ui_note(NOTE(NOTE_WARN, L("USB is on: wait for the PC to finish, then hold L+R.", "USB menyala: tunggu PC selesai, lalu tahan L+R.")));
            p &= ~PSP_CTRL_CROSS;
        }
        if (app_count > 0 && (p & PSP_CTRL_CROSS)) {
            const App *a = &apps[list.sel];
            ui_header(L("Launching", "Menjalankan"));
            printf("%s\n%s\n", a->name, a->path);
            int ret = launch(a);
            // On success this point is never reached
            show_failure(L("Launch", "Menjalankan"), ret);
            dirty = 1;
        }
        if (p & PSP_CTRL_TRIANGLE) { scan_apps(1); list.sel = list.top = 0; dirty = 1; }

        if (dirty) {
            dirty = 0;
            ui_list_scroll(&list, app_count, LIST_ROWS);
            char title[32];
            snprintf(title, sizeof(title), "Homebrew (%d)", app_count);
            ui_header(title);
            if (app_count == 0) {
                printf(L("No homebrew found in PSP/GAME.\n", "Tidak ada homebrew di PSP/GAME.\n"));
            } else {
                for (int i = list.top; i < app_count && i < list.top + LIST_ROWS; i++)
                    ui_item(i == list.sel, "[%s] %.34s", app_tag(&apps[i]), apps[i].name);
                // the app's own XMB icon on the right, like the game list
                icon_load(PIC_ICON0, apps[list.sel].path);
                icon_draw(PIC_ICON0, 480 - 144 - 10, 8 * UI_ROW_CONTENT + 4, 144, 80);
                pspDebugScreenSetXY(1, UI_ROW_DETAIL);
                ui_color(COL_DIM, COL_BG);
                printf("%-*.*s", UI_TEXT_W, UI_TEXT_W, apps[list.sel].path);
                ui_color(COL_TEXT, COL_BG);
                if (app_count >= MAX_APPS)      // the scan stops at the limit
                    ui_note(NOTE(NOTE_INFO, L("List full: only the first 128 apps are shown.",
                                              "Daftar penuh: hanya 128 aplikasi pertama yang tampil.")));
            }
            ui_footer(L("X launch   /\\ rescan   O back",
                        "X jalankan   /\\ pindai   O kembali"));
        }
        sceDisplayWaitVblankStart();
    }
}
