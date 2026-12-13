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
#include "sound.h"
#include "config.h"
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

// △ opens these in the "Now playing" frame: Up/Down choose, Left/Right change.
enum { OPT_FAV, OPT_SHOW, OPT_MODE, OPT_VOL, OPT_BASS, OPT_TREBLE, OPT_SLEEP, OPT_COUNT };

// What the list shows: every song, or only the favorites (kept with the
// pinned games in NYALAUNCY.CFG). view[] maps list rows to songs.
static int view[256], vn, fav_only, sel_song = -1;

static void build_view(void) {
    int n = player_count();
    vn = 0;
    for (int i = 0; i < n && vn < 256; i++)
        if (!fav_only || fav_index(player_path(i)) >= 0) view[vn++] = i;
}

static int view_pos(int song) {
    for (int k = 0; k < vn; k++) if (view[k] == song) return k;
    return -1;
}
// 1 minute is only offered in Developer Mode, for testing the fade
static const int sleep_steps[] = { 0, 1, 15, 30, 45, 60, 90 };
#define SLEEP_STEPS 7

static void opt_change(int o, int d) {
    switch (o) {
    case OPT_FAV:
        if (sel_song >= 0 && fav_toggle(player_path(sel_song)) >= 0) cfg_save();
        break;
    case OPT_SHOW: fav_only = !fav_only; break;
    case OPT_MODE:   player_set_mode((player_mode() + PLAYER_MODES + d) % PLAYER_MODES); break;
    case OPT_VOL:    player_set_volume(player_volume() + d); break;
    case OPT_BASS:   player_set_tone(player_bass() + d, player_treble()); break;
    case OPT_TREBLE: player_set_tone(player_bass(), player_treble() + d); break;
    case OPT_SLEEP: {
        int cur = player_sleep_minutes(), k = 0;
        while (k < SLEEP_STEPS - 1 && sleep_steps[k] < cur) k++;
        do k = (k + d + SLEEP_STEPS) % SLEEP_STEPS;
        while (sleep_steps[k] == 1 && !g_dev);
        player_set_sleep(sleep_steps[k]);
        break;
    }
    }
}

// A value as a small bar: [#####-----] for volume, [--|##---] for tone.
static void opt_value(int o, char *out, int cap) {
    char bar[12];
    switch (o) {
    case OPT_FAV:
        snprintf(out, cap, "%s", sel_song < 0 ? "-" : fav_index(player_path(sel_song)) >= 0
                                 ? L("<3 yes", "<3 ya") : L("no", "tidak"));
        return;
    case OPT_SHOW: snprintf(out, cap, "%s", fav_only ? L("Favorites", "Favorit") : L("All songs", "Semua lagu")); return;
    case OPT_MODE: snprintf(out, cap, "%s", mode_name(player_mode())); return;
    case OPT_VOL:
        for (int i = 0; i < 10; i++) bar[i] = i < player_volume() ? '#' : '-';
        bar[10] = 0; snprintf(out, cap, "%s %d", bar, player_volume()); return;
    case OPT_BASS: case OPT_TREBLE: {
        int v = o == OPT_BASS ? player_bass() : player_treble();
        for (int i = 0; i < 7; i++) bar[i] = i == 3 ? '|' : (v > 0 && i > 3 && i <= 3 + v) || (v < 0 && i < 3 && i >= 3 + v) ? '#' : '-';
        bar[7] = 0; snprintf(out, cap, "%s %+d", bar, v); return;
    }
    case OPT_SLEEP: {
        int left = player_sleep_left();
        if (!left) snprintf(out, cap, "%s", L("Off", "Mati"));
        else snprintf(out, cap, "%d min (%d:%02d)", player_sleep_minutes(), left / 60, left % 60);
        return;
    }
    }
}

static void draw_opts(int sel) {
    static const char *names[2][OPT_COUNT] = {
        { "Fav", "Show", "Mode", "Volume", "Bass", "Treble", "Sleep" },
        { "Favorit", "Lihat", "Mode", "Volume", "Bass", "Treble", "Tidur" },
    };
    for (int r = 5; r <= 27; r++) { pspDebugScreenSetXY(NP_C - 1, r); ui_color(COL_TEXT, COL_BG); printf("%-*s", NP_W + 1, ""); }
    for (int o = 0; o < OPT_COUNT; o++) {
        char v[40], row[64];
        opt_value(o, v, sizeof(v));
        snprintf(row, sizeof(row), "%-8s%s", names[g_lang][o], v);
        ui_item_at(NP_C - 1, 6 + o * 2, NP_W + 1, o == sel, row);
    }
    pspDebugScreenSetXY(NP_C, 21); ui_color(COL_DIM, COL_BG);
    printf("%-*.*s", NP_W, NP_W, L("Left/Right: change", "Kiri/Kanan: ubah"));
    pspDebugScreenSetXY(NP_C, 22);
    printf("%-*.*s", NP_W, NP_W, L("/\\ or O: done", "/\\ atau O: selesai"));
    pspDebugScreenSetXY(NP_C, 24);
    printf("%-*.*s", NP_W, NP_W, L("Sleep: fades out, stops.", "Tidur: pelan, lalu stop."));
    ui_color(COL_TEXT, COL_BG);
}

static void draw_list(const UiList *list, int playing) {
    for (int i = 0; i < LIST_ROWS; i++) {
        int k = list->top + i;
        if (k >= vn) { pspDebugScreenSetXY(1, LIST_TOP + i); ui_color(COL_TEXT, COL_BG); printf("%-*s", LIST_W + 3, ""); continue; }
        int idx = view[k];
        char title[64], row[64];
        player_title(idx, title, sizeof(title));
        // "*" playing, "+" favorite
        snprintf(row, sizeof(row), "%c%c%s", idx == playing ? '*' : ' ',
                 fav_index(player_path(idx)) >= 0 ? '+' : ' ', title);
        ui_item_at(1, LIST_TOP + i, LIST_W, k == list->sel, row);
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
    char m[48];
    int left = player_sleep_left();
    if (left) snprintf(m, sizeof(m), L("%s  Zz %d:%02d", "%s  Zz %d:%02d"), mode_name(player_mode()), left / 60, left % 60);
    else snprintf(m, sizeof(m), "%s", mode_name(player_mode()));
    put(25, COL_DIM, m);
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
    player_scan(!ms0_is_alias());
    player_set_volume(g_mvol);                  // remembered in NYALAUNCY.CFG
    player_set_tone(g_mbass, g_mtreble);
    build_view();
    int n = vn;
    UiList list = { 0, 0 };
    int playing = player_current();
    if (playing >= 0 && view_pos(playing) >= 0) {
        list.sel = view_pos(playing);
        list.top = list.sel > LIST_ROWS / 2 ? list.sel - LIST_ROWS / 2 : 0;
    }
    int dirty = 1, now_dirty = 1, last_playing = -2, last_paused = -1, frames = 0;
    UiNote note = NO_NOTE;
    int opts = 0, osel = 0;
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) dirty = 1;
        if (opts) {                                  // the options take the D-pad
            if (p & (PSP_CTRL_TRIANGLE | PSP_CTRL_CIRCLE)) {
                opts = 0; dirty = 1; p = 0;
                if (player_volume() != g_mvol || player_bass() != g_mbass || player_treble() != g_mtreble) {
                    g_mvol = player_volume(); g_mbass = player_bass(); g_mtreble = player_treble();
                    cfg_save();                  // remembered for next time
                }
                build_view();                    // the list may now show other songs
                n = vn;
                if (list.sel >= n) list.sel = n > 0 ? n - 1 : 0;
                if (list.top > list.sel) list.top = list.sel;
            }
            if (p & PSP_CTRL_UP)    { osel = (osel + OPT_COUNT - 1) % OPT_COUNT; sound_play(SND_MOVE); }
            if (p & PSP_CTRL_DOWN)  { osel = (osel + 1) % OPT_COUNT; sound_play(SND_MOVE); }
            if (p & PSP_CTRL_LEFT)  { opt_change(osel, -1); sound_play(SND_MOVE); }
            if (p & PSP_CTRL_RIGHT) { opt_change(osel, 1); sound_play(SND_MOVE); }
            if (p & (PSP_CTRL_UP | PSP_CTRL_DOWN | PSP_CTRL_LEFT | PSP_CTRL_RIGHT)) draw_opts(osel);
            if (opts && (p & PSP_CTRL_CROSS)) p &= ~PSP_CTRL_CROSS;
            p &= ~(PSP_CTRL_UP | PSP_CTRL_DOWN | PSP_CTRL_LEFT | PSP_CTRL_RIGHT | PSP_CTRL_TRIANGLE);
            if (player_sleep_left() && ++frames % 30 == 0) draw_opts(osel);   // the timer counts down
        }
        if (p & PSP_CTRL_CIRCLE) return;                         // music keeps playing
        if (n > 0 && ui_list_input(&list, p, n, LIST_ROWS)) { ui_list_scroll(&list, n, LIST_ROWS); dirty = 1; }
        if ((p & PSP_CTRL_CROSS) && n > 0) {
            // In Favorites only the favorites play on; in All, the library
            if (fav_only) player_set_playlist(view, vn); else player_set_playlist(NULL, 0);
            int r = player_play(view[list.sel]);
            note = r < 0 ? NOTE(NOTE_ERROR, L("Could not play this file.", "File ini tidak bisa diputar.")) : NO_NOTE;
            dirty = 1;
        }
        if (p & PSP_CTRL_SQUARE)   player_pause();
        if (p & PSP_CTRL_LTRIGGER) player_skip(0);
        if (p & PSP_CTRL_RTRIGGER) player_skip(1);
        if (p & PSP_CTRL_START)    { player_stop(); dirty = 1; }
        if (p & PSP_CTRL_TRIANGLE) { opts = 1; osel = 0; sel_song = n > 0 ? view[list.sel] : -1; draw_opts(osel); }

        playing = player_current();
        if (playing != last_playing) {
            if (playing >= 0 && last_playing >= 0 && n > 0 && view[list.sel] == last_playing
                && view_pos(playing) >= 0) {                                     // follow the music
                list.sel = view_pos(playing);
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
            if (n == 0 && fav_only) {
                pspDebugScreenSetXY(2, 6);
                ui_color(COL_TEXT, COL_BG);
                printf(L("No favorite songs yet.", "Belum ada lagu favorit."));
                pspDebugScreenSetXY(2, 8);
                ui_color(COL_DIM, COL_BG);
                printf(L("/\\ > Show: All songs, pick a song,", "/\\ > Lihat: Semua lagu, pilih lagu,"));
                pspDebugScreenSetXY(2, 9);
                printf(L("then /\\ > Fav.", "lalu /\\ > Favorit."));
            } else if (n == 0) {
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
            if (fav_only) snprintf(t, sizeof(t), L("Favorites %d", "Favorit %d"), n);
            else snprintf(t, sizeof(t), L("Library %d", "Koleksi %d"), n);
            ui_frame(0, LIST_TOP - 1, LIST_W + 3, LIST_TOP + LIST_ROWS, t);
            ui_frame(NP_C - 2, LIST_TOP - 1, UI_COLS - 1, LIST_TOP + LIST_ROWS, L("Now playing", "Sedang diputar"));
            ui_note(note);
            ui_footer(L("X play  [] pause  L/R prev/next  /\\ sound  START stop  O back",
                        "X putar  [] jeda  L/R mundur/maju  /\\ suara  START stop  O kembali"));
            if (opts) draw_opts(osel);
        }
        if (!opts) {
            if (now_dirty) { now_dirty = 0; draw_now(playing); draw_live(); }
            if (++frames % 3 == 0) draw_live();
            if (frames % 60 == 0 && player_sleep_left()) now_dirty = 1;   // the timer counts down
        }
        sceDisplayWaitVblankStart();
    }
}
