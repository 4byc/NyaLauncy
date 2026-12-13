// Developer tools (Settings > System, with Developer Mode on): replay the
// boot animation, read MUSIC.LOG on the PSP, a small debug overlay, clear the
// game title cache, and try every sound and the theme's effect.
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspiofilemgr.h>
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "ui.h"
#include "lang.h"
#include "intro.h"
#include "sound.h"
#include "fx.h"
#include "fsutil.h"
#include "config.h"
#include "player.h"
#define printf ui_printf

#define LOG_PATH "ef0:/PSP/GAME/NyaLauncy/MUSIC.LOG"

enum { DT_INTRO, DT_LOG, DT_OVERLAY, DT_CACHE, DT_SOUNDS, DT_FX, DT_BACK, DT_COUNT };

static const char *dt_name(int i) {
    switch (i) {
    case DT_INTRO:   return L("Replay boot animation", "Putar ulang animasi boot");
    case DT_LOG:     return L("Music log", "Log musik");
    case DT_OVERLAY: return ui_debug_overlay() ? L("Debug overlay: On", "Overlay debug: Nyala")
                                               : L("Debug overlay: Off", "Overlay debug: Mati");
    case DT_CACHE:   return L("Clear game title cache", "Hapus cache judul game");
    case DT_SOUNDS:  return L("Sound test", "Tes suara");
    case DT_FX:      return L("Theme effect test", "Tes efek tema");
    default:         return L("Back", "Kembali");
    }
}

static const char *dt_desc(int i) {
    switch (i) {
    case DT_INTRO:   return L("Plays the boot animation and this theme's Nya scene.", "Memutar animasi boot dan adegan Nya tema ini.");
    case DT_LOG:     return L("Why songs failed to play, newest last.", "Kenapa lagu gagal diputar, terbaru di bawah.");
    case DT_OVERLAY: return L("RAM and songs kept for USB, on the bottom line.", "RAM dan lagu untuk USB, di baris bawah.");
    case DT_CACHE:   return L("NYALIB.TXT: every game title is read again.", "NYALIB.TXT: semua judul game dibaca ulang.");
    case DT_SOUNDS:  return L("Plays every menu sound and Nya's meow.", "Memutar semua suara menu dan meong Nya.");
    case DT_FX:      return L("Five seconds of this theme's weather.", "Lima detik cuaca tema ini.");
    default:         return L("Back to Settings.", "Kembali ke Pengaturan.");
    }
}

// The last lines of MUSIC.LOG, as many as fit.
static void show_log(void) {
    static char buf[8192];
    int n = fs_read(LOG_PATH, buf, sizeof(buf) - 1);
    ui_header(L("Music log", "Log musik"));
    if (n <= 0) {
        pspDebugScreenSetXY(2, UI_ROW_CONTENT);
        printf("%s", L("No log: no song has failed yet.", "Belum ada log: belum ada lagu yang gagal."));
    } else {
        buf[n] = 0;
        const int rows = UI_LIST_ROWS;
        char *start = buf + n;                       // walk back `rows` lines
        int lines = 0;
        while (start > buf && lines <= rows) { start--; if (*start == '\n') lines++; }
        if (*start == '\n') start++;
        int row = UI_ROW_CONTENT;
        for (char *p = start; *p && row < UI_ROW_CONTENT + rows; row++) {
            char *e = strchr(p, '\n');
            int len = e ? (int)(e - p) : (int)strlen(p);
            pspDebugScreenSetXY(1, row);
            ui_color(COL_TEXT, COL_BG);
            printf("%-*.*s", UI_TEXT_W, len < UI_TEXT_W ? len : UI_TEXT_W, p);
            if (!e) break;
            p = e + 1;
        }
    }
    ui_footer(L("Any button: back", "Tombol apa saja: kembali"));
    ui_wait_button();
}

static void sound_test(void) {
    static const char *names[2][SND_COUNT] = {
        { "Move", "OK", "Back", "Error", "Meow" },
        { "Gerak", "OK", "Kembali", "Error", "Meong" },
    };
    ui_header(L("Sound test", "Tes suara"));
    for (int s = 0; s < SND_COUNT; s++) {
        pspDebugScreenSetXY(2, UI_ROW_CONTENT + s * 2);
        ui_color(COL_ACCENT2, COL_BG);
        printf("> %s", names[g_lang][s]);
        sound_play(s);
        for (int f = 0; f < 50; f++) sceDisplayWaitVblankStart();
        pspDebugScreenSetXY(2, UI_ROW_CONTENT + s * 2);
        ui_color(COL_DIM, COL_BG);
        printf("  %s", names[g_lang][s]);
    }
    if (!g_sound) ui_note(NOTE(NOTE_WARN, L("Sound is off in Settings.", "Suara dimatikan di Pengaturan.")));
    ui_footer(L("Any button: back", "Tombol apa saja: kembali"));
    ui_wait_button();
}

// Each theme's weather, until O. L/R try the other themes; the theme you
// had comes back afterwards (nothing is saved).
static void fx_test(void) {
    static const char *names[] = { "Classic: stars", "Midnight: fireflies", "Sakura: petals", "Matrix: green rain" };
    int saved = g_theme, dirty = 1;
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & PSP_CTRL_CIRCLE) break;
        if (p & (PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER)) {
            g_theme = (g_theme + ((p & PSP_CTRL_RTRIGGER) ? 1 : THEME_COUNT - 1)) % THEME_COUNT;
            dirty = 1;
        }
        if (dirty || (p & UI_REDRAW)) {
            dirty = 0;
            fx_clear();
            ui_header(L("Theme effect", "Efek tema"));
            ui_no_frame();
            pspDebugScreenSetXY(2, UI_ROW_CONTENT);
            ui_color(COL_ACCENT2, COL_BG);
            printf("%s", g_theme < 4 ? names[g_theme] : "");
            if (g_motion) {
                pspDebugScreenSetXY(2, UI_ROW_CONTENT + 2);
                ui_color(COL_WARN, COL_BG);
                printf("%s", L("Reduce motion is on: effects are off.", "Kurangi animasi nyala: efek mati."));
            }
            ui_footer(L("L/R theme   O back", "L/R tema   O kembali"));
            fx_area(0, 8 * (UI_ROW_CONTENT + 2), 479, 8 * UI_ROW_STATUS, 60);
        }
        fx_step();
        sceDisplayWaitVblankStart();
    }
    fx_clear();
    g_theme = saved;
}

void dev_tools_screen(void) {
    UiList list = { 0, 0 };
    int dirty = 1;
    UiNote note = NO_NOTE;
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) dirty = 1;
        if (p & PSP_CTRL_CIRCLE) return;
        if (ui_list_input(&list, p, DT_COUNT, 0)) { note = NO_NOTE; dirty = 1; }
        if (p & PSP_CTRL_CROSS) {
            note = NO_NOTE;
            switch (list.sel) {
            case DT_INTRO:   intro_play(); break;
            case DT_LOG:     show_log(); break;
            case DT_OVERLAY: ui_set_debug_overlay(!ui_debug_overlay()); break;
            case DT_CACHE:
                note = games_forget_titles() == 0
                     ? NOTE(NOTE_OK, L("Cleared. Titles are read again in Games.", "Dihapus. Judul dibaca ulang di Game."))
                     : NOTE(NOTE_ERROR, L("Could not clear (USB on?).", "Gagal menghapus (USB nyala?)."));
                break;
            case DT_SOUNDS:  sound_test(); break;
            case DT_FX:      fx_test(); break;
            default:         return;
            }
            dirty = 1;
        }
        if (dirty) {
            dirty = 0;
            ui_header(L("Developer tools", "Alat developer"));
            for (int i = 0; i < DT_COUNT; i++) ui_item(i == list.sel, "%s", dt_name(i));
            printf("\n");
            ui_color(COL_DIM, COL_BG);
            printf(" %s\n", dt_desc(list.sel));
            ui_color(COL_TEXT, COL_BG);
            ui_note(note);
            ui_footer(L("X select   O back", "X pilih   O kembali"));
        }
        sceDisplayWaitVblankStart();
    }
}
