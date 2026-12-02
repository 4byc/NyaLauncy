// Plugin Manager: turn plugins on/off in ARK's PLUGINS.TXT.
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspiofilemgr.h>
#include <string.h>
#include <stdio.h>
#include "plugins_core.h"
#include "ui.h"
#include "lang.h"
#include "fsutil.h"

#define printf pspDebugScreenPrintf

// PLUGINS.TXT locations read by ARK: ef0 = PSP Go internal storage, ms0 = Memory Stick.
static const char *candidates[] = {
    "ef0:/SEPLUGINS/PLUGINS.TXT",
    "ms0:/SEPLUGINS/PLUGINS.TXT",
    "ef0:/PSP/SAVEDATA/ARK_01234/PLUGINS.TXT",
    "ms0:/PSP/SAVEDATA/ARK_01234/PLUGINS.TXT",
};
#define N_CANDIDATES (int)(sizeof(candidates) / sizeof(candidates[0]))

#define MAX_FILES   4
#define MAX_ENTRIES 128
#define BUF_SIZE    (PC_MAX_LINES * PC_LINE_LEN)

static PluginFile files[MAX_FILES];
static const char *file_paths[MAX_FILES];
static int file_dirty[MAX_FILES];
static int file_count;

typedef struct { int file; PluginEntry e; } Item;
static Item items[MAX_ENTRIES];
static int item_count;

static char io_buf[BUF_SIZE];

static void load_all(void) {
    file_count = 0;
    item_count = 0;
    int skip_ms0 = ms0_is_alias();     // ms0: is the internal storage again
    for (int i = 0; i < N_CANDIDATES && file_count < MAX_FILES; i++) {
        if (skip_ms0 && candidates[i][0] == 'm') continue;
        int n = fs_read(candidates[i], io_buf, BUF_SIZE);
        if (n < 0) continue;
        PluginFile *f = &files[file_count];
        if (pc_load(f, io_buf, n) < 0) continue;   // too long: leave it untouched
        file_paths[file_count] = candidates[i];
        file_dirty[file_count] = 0;

        static PluginEntry tmp[MAX_ENTRIES];
        int found = pc_parse(f, tmp, MAX_ENTRIES - item_count);
        for (int k = 0; k < found; k++) {
            items[item_count].file = file_count;
            items[item_count].e = tmp[k];
            item_count++;
        }
        file_count++;
    }
}

// Saves every changed file crash-safely; the previous copy stays as PLUGINS.BAK.
static int save_all(void) {
    for (int i = 0; i < file_count; i++) {
        if (!file_dirty[i]) continue;
        int len = pc_serialize(&files[i], io_buf, BUF_SIZE);
        if (len < 0) return -1;
        if (fs_write_safe(file_paths[i], io_buf, len) < 0) return -2;
        file_dirty[i] = 0;
    }
    return 0;
}

void plugins_count(int *on, int *off) {
    load_all();
    *on = *off = 0;
    for (int i = 0; i < item_count; i++) {
        if (items[i].e.enabled) (*on)++;
        else (*off)++;
    }
}

// RemoteJoyLite (screen mirroring) takes the USB port for itself, so USB
// storage mode cannot start while it is on. Used to explain a USB failure.
int plugins_usb_busy(void) {
    load_all();
    for (int i = 0; i < item_count; i++)
        if (items[i].e.enabled && strstr(items[i].e.path, "RemoteJoy")) return 1;
    return 0;
}

static int any_dirty(void) {
    for (int i = 0; i < file_count; i++) if (file_dirty[i]) return 1;
    return 0;
}

static const char *basename_of(const char *p) {
    const char *s = strrchr(p, '/');
    return s ? s + 1 : p;
}

// The PC and the PSP must never write to the same storage at the same time.
#define USB_BLOCKS_SAVE NOTE(NOTE_WARN, L("USB is on: eject on the PC, hold L+R, then save.", \
                                          "USB menyala: eject di PC, tahan L+R, lalu simpan."))

static const char *title(void) { return L("Plugins", "Plugin"); }

void plugin_manager_screen(void) {
    load_all();
    UiList list = { 0, 0 };
    UiNote note = NO_NOTE;
    int dirty = 1;

    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) dirty = 1;

        if (p & PSP_CTRL_CIRCLE) {
            if (!any_dirty()) return;
            ui_header(title());
            printf(L("You have unsaved changes.\n\n", "Ada perubahan yang belum disimpan.\n\n"));
            printf(L("START: save and exit\n", "START: simpan lalu keluar\n"));
            printf(L("O    : discard changes\n", "O    : buang perubahan\n"));
            printf(L("X    : cancel, back to the list\n", "X    : batal, kembali ke daftar\n"));
            while (1) {
                unsigned int q = ui_read_pressed();
                if (q & PSP_CTRL_START) {
                    if (usb_is_on()) { note = USB_BLOCKS_SAVE; break; }
                    if (save_all() == 0) return;
                    note = NOTE(NOTE_ERROR, L("SAVE FAILED! The old file was not changed.",
                                              "GAGAL MENYIMPAN! File lama tidak diubah."));
                    break;
                }
                if (q & PSP_CTRL_CIRCLE) return;
                if (q & PSP_CTRL_CROSS) break;
                sceDisplayWaitVblankStart();
            }
            dirty = 1;
        }

        if (ui_list_input(&list, p, item_count, UI_LIST_ROWS)) dirty = 1;
        if (item_count > 0 && (p & PSP_CTRL_CROSS)) {
            Item *it = &items[list.sel];
            it->e.enabled = !it->e.enabled;
            pc_apply(&files[it->file], &it->e);
            file_dirty[it->file] = 1;
            note = NOTE(NOTE_INFO, L("Not saved yet. Press START to save.",
                                     "Belum disimpan. Tekan START untuk menyimpan."));
            dirty = 1;
        }
        if (p & PSP_CTRL_START) {
            if (!any_dirty())         note = NOTE(NOTE_INFO, L("Nothing to save.", "Tidak ada yang perlu disimpan."));
            else if (usb_is_on())     note = USB_BLOCKS_SAVE;
            else if (save_all() == 0) note = NOTE(NOTE_OK, L("Saved. Restart the PSP to apply.",
                                                             "Tersimpan. Restart PSP agar berlaku."));
            else                      note = NOTE(NOTE_ERROR, L("SAVE FAILED!", "GAGAL MENYIMPAN!"));
            dirty = 1;
        }

        if (dirty) {
            dirty = 0;
            ui_list_scroll(&list, item_count, UI_LIST_ROWS);
            ui_header(title());
            if (file_count == 0) {
                printf(L("PLUGINS.TXT not found.\n\n", "PLUGINS.TXT tidak ditemukan.\n\n"));
                printf(L("Searched in:\n", "Sudah dicari di:\n"));
                for (int i = 0; i < N_CANDIDATES; i++) printf("  %s\n", candidates[i]);
            } else if (item_count == 0) {
                printf(L("No plugins listed in PLUGINS.TXT yet.\n",
                         "Belum ada plugin di PLUGINS.TXT.\n"));
            } else {
                for (int i = list.top; i < item_count && i < list.top + UI_LIST_ROWS; i++) {
                    Item *it = &items[i];
                    ui_item(i == list.sel, "[%s] %-9.9s %.40s",
                            it->e.enabled ? "ON " : "OFF", it->e.runlevel,
                            basename_of(it->e.path));
                }
                ui_color(COL_DIM, COL_BG);
                pspDebugScreenSetXY(1, UI_ROW_DETAIL - 1);
                printf("%-*.*s", UI_TEXT_W, UI_TEXT_W, items[list.sel].e.path);
                pspDebugScreenSetXY(1, UI_ROW_DETAIL);
                printf("File: %-60.60s", file_paths[items[list.sel].file]);
                ui_color(COL_TEXT, COL_BG);
            }
            ui_note(note);
            ui_footer(L("X on/off   START save   O back   L+R USB",
                        "X on/off   START simpan   O kembali   L+R USB"));
        }
        sceDisplayWaitVblankStart();
    }
}
