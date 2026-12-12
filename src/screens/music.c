// Music screen: the MP3 library on the left, "Now playing" on the right with
// a live visualizer and progress bar. Music keeps playing after O; START
// stops it.
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "ui.h"
#include "lang.h"
#include "player.h"
#define printf ui_printf

#define LIST_TOP  5
#define LIST_ROWS 22
#define LIST_W    35
#define NP_C      41                    // "Now playing" text column
#define NP_W      25
#define VIS_X     (NP_C * UI_CELL_W)
#define VIS_Y     (13 * UI_CELL_H)
#define VIS_H     56
#define BAR_Y     (22 * UI_CELL_H + 3)
#define BAR_W     (NP_W * UI_CELL_W)

static const char *mode_name(int m) {
    switch (m) {
    case PLAYER_REPEAT_ALL: return L("Repeat all", "Ulangi semua");
    case PLAYER_REPEAT_ONE: return L("Repeat one", "Ulangi satu");
    case PLAYER_SHUFFLE:    return L("Shuffle", "Acak");
    default:                return L("Play through", "Putar urut");
    }
}

static void draw_list(const UiList *list, int playing) {
    int n = player_count();
    for (int i = 0; i < LIST_ROWS; i++) {
        int idx = list->top + i;
        if (idx >= n) { pspDebugScreenSetXY(1, LIST_TOP + i); ui_color(COL_TEXT, COL_BG); printf("%-*s", LIST_W + 3, ""); continue; }
        char title[64], row[64];
        player_title(idx, title, sizeof(title));
        snprintf(row, sizeof(row), "%s%s", idx == playing ? "* " : "  ", title);
        ui_item_at(1, LIST_TOP + i, LIST_W, idx == list->sel, row);
    }
}

static void fmt_time(char *out, int cap, int s) { snprintf(out, cap, "%d:%02d", s / 60, s % 60); }

// Title, artist, album, state and what plays next: redrawn when the track
// changes or is paused. Songs without tags use the file and folder name.
static void put(int row, u32 col, const char *s) {
    pspDebugScreenSetXY(NP_C, row);
    ui_color(col, COL_BG);
    printf("%-*.*s", NP_W, NP_W, s);
}

static void draw_now(int playing) {
    for (int r = 5; r < 12; r++) put(r, COL_TEXT, "");
    put(26, COL_TEXT, "");
    if (playing < 0) {
        put(6, COL_DIM, L("Nothing playing.", "Tidak ada lagu."));
        put(8, COL_DIM, L("X plays the selected song.", "X memutar lagu terpilih."));
        int stage, err = player_error(&stage);
        if (err) {
            char a[40], b[40];
            snprintf(a, sizeof(a), L("Could not play (step %d,", "Gagal diputar (langkah %d,"), stage);
            snprintf(b, sizeof(b), "code 0x%08X)", err);
            put(10, COL_BAD, a);
            put(11, COL_BAD, b);
        }
    } else {
        const Id3Info *m = player_meta();
        char title[64], folder[64];
        if (m->title[0]) snprintf(title, sizeof(title), "%s", m->title);
        else player_title(playing, title, sizeof(title));
        const char *p = player_path(playing);
        snprintf(folder, sizeof(folder), "%s", p + 11);         // after "ef0:/MUSIC/"
        char *slash = strrchr(folder, '/');
        if (slash) *slash = '\0'; else folder[0] = '\0';
        put(5, COL_ACCENT2, title);
        if ((int)strlen(title) > NP_W) put(6, COL_ACCENT2, title + NP_W);
        put(7, COL_TEXT, m->artist[0] ? m->artist : "");
        put(8, COL_DIM, m->album[0] ? m->album : folder[0] ? folder
                       : !strncmp(p, "ef0", 3) ? L("Internal", "Internal") : "Memory Stick");
        put(10, player_paused() ? COL_WARN : COL_GOOD, player_paused() ? L("Paused", "Dijeda") : L("Playing", "Memutar"));
        int next = player_upcoming();
        if (next >= 0) {
            char t[48], row[64];
            player_title(next, t, sizeof(t));
            snprintf(row, sizeof(row), L("Next: %s", "Lalu: %s"), t);
            put(26, COL_DIM, row);
        }
    }
    put(25, COL_DIM, mode_name(player_mode()));
}

// Visualizer, progress bar and time: every few frames.
static void draw_live(void) {
    int bw = (NP_W * UI_CELL_W) / PLAYER_BANDS;
    for (int b = 0; b < PLAYER_BANDS; b++) {
        int h = player_level(b) * VIS_H / 255;
        int x = VIS_X + b * bw;
        ui_px_rect(x, VIS_Y, bw - 3, VIS_H - h, COL_BG);
        ui_px_rect(x, VIS_Y + VIS_H - h, bw - 3, h, b % 3 == 0 ? COL_ACCENT : COL_ACCENT2);
    }
    int pos, dur;
    player_time(&pos, &dur);
    int fill = dur > 0 ? BAR_W * (pos > dur ? dur : pos) / dur : 0;
    ui_px_rect(VIS_X, BAR_Y, BAR_W, 2, COL_LINE);
    ui_px_rect(VIS_X, BAR_Y, fill, 2, COL_ACCENT);
    char a[12], b[12];
    fmt_time(a, sizeof(a), pos); fmt_time(b, sizeof(b), dur);
    pspDebugScreenSetXY(NP_C, 23);
    ui_color(COL_TEXT, COL_BG);
    if (player_current() >= 0) printf("%-*s", NP_W, "");
    pspDebugScreenSetXY(NP_C, 23);
    if (player_current() >= 0) printf("%s / %s", a, b);
}

void music_screen(void) {
    ui_header(L("Music", "Musik"));
    ui_no_frame();
    ui_color(COL_DIM, COL_BG);
    pspDebugScreenSetXY(2, 6);
    printf(L("Looking for music...", "Mencari musik..."));
    int n = player_scan(!ms0_is_alias());
    UiList list = { 0, 0 };
    int playing = player_current();
    if (playing >= 0) { list.sel = playing; list.top = playing > LIST_ROWS / 2 ? playing - LIST_ROWS / 2 : 0; }
    int dirty = 1, now_dirty = 1, last_playing = -2, last_paused = -1, frames = 0;
    UiNote note = NO_NOTE;
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) dirty = 1;
        if (p & PSP_CTRL_CIRCLE) return;                         // music keeps playing
        if (n > 0 && ui_list_input(&list, p, n, LIST_ROWS)) { ui_list_scroll(&list, n, LIST_ROWS); dirty = 1; }
        if ((p & PSP_CTRL_CROSS) && n > 0) {
            int r = player_play(list.sel);
            note = r < 0 ? NOTE(NOTE_ERROR, L("Could not play this file.", "File ini tidak bisa diputar.")) : NO_NOTE;
            dirty = 1;
        }
        if (p & PSP_CTRL_SQUARE)   player_pause();
        if (p & PSP_CTRL_LTRIGGER) player_skip(0);
        if (p & PSP_CTRL_RTRIGGER) player_skip(1);
        if (p & PSP_CTRL_START)    { player_stop(); dirty = 1; }
        if (p & PSP_CTRL_TRIANGLE) { player_set_mode(player_mode() + 1); now_dirty = 1; }

        playing = player_current();
        if (playing != last_playing) {
            if (playing >= 0 && last_playing >= 0 && list.sel == last_playing) {   // follow the music
                list.sel = playing;
                if (list.sel < list.top || list.sel >= list.top + LIST_ROWS)
                    list.top = list.sel > LIST_ROWS / 2 ? list.sel - LIST_ROWS / 2 : 0;
            }
            last_playing = playing; dirty = 1;
        }
        if (player_paused() != last_paused) { last_paused = player_paused(); now_dirty = 1; }

        if (dirty) {
            dirty = 0; now_dirty = 1;
            ui_header(L("Music", "Musik"));
            ui_no_frame();
            if (n == 0) {
                pspDebugScreenSetXY(2, 6);
                ui_color(COL_TEXT, COL_BG);
                printf(L("No MP3s found.", "Tidak ada MP3."));
                pspDebugScreenSetXY(2, 8);
                ui_color(COL_DIM, COL_BG);
                printf(L("Put them in MUSIC on the internal storage", "Taruh di folder MUSIC di memori internal"));
                pspDebugScreenSetXY(2, 9);
                printf(L("or the Memory Stick (subfolders are fine).", "atau Memory Stick (boleh pakai subfolder)."));
            } else draw_list(&list, playing);
            char t[32];
            snprintf(t, sizeof(t), L("Library %d", "Koleksi %d"), n);
            ui_frame(0, LIST_TOP - 1, LIST_W + 3, LIST_TOP + LIST_ROWS, t);
            ui_frame(NP_C - 2, LIST_TOP - 1, UI_COLS - 1, LIST_TOP + LIST_ROWS, L("Now playing", "Sedang diputar"));
            ui_note(note);
            ui_footer(L("X play   [] pause   L/R prev/next   /\\ mode   START stop",
                        "X putar   [] jeda   L/R mundur/maju   /\\ mode   START stop"));
        }
        if (now_dirty) { now_dirty = 0; draw_now(playing); draw_live(); }
        if (++frames % 3 == 0) draw_live();
        sceDisplayWaitVblankStart();
    }
}
