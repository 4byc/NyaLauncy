// Home: the main menu with its dashboard (counts, storage and battery bars),
// item descriptions, rotating tips, Nya the NerdCat, and auto-start.
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <psppower.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "app.h"
#include "ui.h"
#include "icon.h"
#include "sound.h"
#include "lang.h"
#include "config.h"
#include "fsutil.h"

#define printf ui_printf

// ---------- main menu ----------
// Only the things used most live on the main menu; everything else is in
// Settings, with button shortcuts shown in the footer.
#define MENU_COUNT 7
static const char *menu[LANG_COUNT][MENU_COUNT] = {
    { "Game", "Homebrew", "Music", "Video", "Files", "Plugins", "Settings" },
    { "Game", "Homebrew", "Musik", "Video", "File",  "Plugin",  "Pengaturan" },
};

static const char *menu_desc[LANG_COUNT][MENU_COUNT][2] = {
    {
        { "Play your ISO/CSO/ZSO games from the internal",  "storage or the Memory Stick." },
        { "Launch homebrew and PSN games from PSP/GAME",    "on any storage. PS1 games are in Game." },
        { "Play the MP3s in MUSIC. It keeps playing while",  "you browse; START in Music stops it." },
        { "Watch the UMD Video ISOs in ISO/VIDEO with the",  "XMB's own player." },
        { "Copy, move and delete files; back up or delete", "save data. No PC needed." },
        { "Turn ARK plugins on or off. Changes apply after", "a restart." },
        { "Display & Sound, Games, System (USB, boot, info)", "and Power. Shortcut: /\\" },
    },
    {
        { "Mainkan game ISO/CSO/ZSO dari memori internal",  "atau Memory Stick." },
        { "Jalankan homebrew dan game PSN dari PSP/GAME",   "di penyimpanan mana pun. Game PS1 ada di Game." },
        { "Putar MP3 di folder MUSIC. Tetap jalan saat",      "kamu menjelajah; START di Musik menghentikan." },
        { "Tonton ISO UMD Video di ISO/VIDEO dengan",        "pemutar bawaan XMB." },
        { "Salin, pindah dan hapus file; backup atau hapus", "save data. Tanpa PC." },
        { "Nyalakan atau matikan plugin ARK. Berlaku",       "setelah PSP di-restart." },
        { "Tampilan & Suara, Game, Sistem (USB, boot, info)", "dan Daya. Pintasan: /\\" },
    },
};

#define TIP_COUNT 10
static const char *tips[LANG_COUNT][TIP_COUNT] = {
    {
        "Hold L+R to toggle USB from any screen.",
        "In Game: L/R switch categories, [] pins a favorite.",
        "Plugin changes need a PSP restart to apply.",
        "Eject the drive on your PC before turning USB off.",
        "Saving plugins is blocked while USB is on.",
        "The cat blinks every few seconds. Say hi!",
        "Testing builds? Developer Mode is in Settings > System.",
        "Hold SELECT for a second to enter Nerd Mode.",
        "Idle for a minute? Nya takes a nap. Tap 3x to wake.",
        "/\\ opens Settings straight from the main menu.",
    },
    {
        "Tahan L+R untuk USB dari layar mana pun.",
        "Di Game: L/R ganti kategori, [] menyematkan favorit.",
        "Perubahan plugin berlaku setelah PSP di-restart.",
        "Eject drive di PC sebelum mematikan USB.",
        "Menyimpan plugin diblokir selama USB menyala.",
        "Kucingnya berkedip tiap beberapa detik. Sapa dia!",
        "Tes build baru? Mode Developer ada di Pengaturan > Sistem.",
        "Tahan SELECT sedetik untuk masuk Nerd Mode.",
        "Diam semenit? Nya tidur. Tekan 3x untuk membangunkan.",
        "/\\ langsung membuka Pengaturan dari menu utama.",
    },
};

#define MENU_W   24         // menu column width

typedef struct {
    int games_int, games_ms, homebrew, plugins_on, plugins_off;
} Stats;

static Stats stats;
static char last_title[64];     // the last played game, for the "Last" line

static void refresh_stats(void) {
    games_count(&stats.games_int, &stats.games_ms);
    stats.homebrew = homebrew_count();
    plugins_count(&stats.plugins_on, &stats.plugins_off);
    // The title is looked up only when the last game changes; the cheap
    // exists check still runs, since a game can be moved or deleted.
    static char last_path[256];
    if (g_recent_count > 0 && fs_exists(g_recent[0])) {
        if (!last_title[0] || strcmp(last_path, g_recent[0]) != 0) {
            snprintf(last_path, sizeof(last_path), "%s", g_recent[0]);
            games_title_of(g_recent[0], last_title, sizeof(last_title));
        }
    } else {
        last_title[0] = '\0';
    }
}

// ---------- layout (like the Nintendo Switch home) ----------
// Top: a row of game cards, the last played first and "All games" at the
// end; the selected card is bigger and framed. Under it: the title of the
// selected card. Bottom: a row of round icons for everything else.
// Left/Right move along a row, Up/Down switch rows.
#define MAX_CARDS  6                    // recent games (RECENT_MAX) + All games
#define CARDS_SHOWN 3
#define ICON_COUNT 7
#define ICON_Y     172                  // centre of the round icons (pixels)
#define ICON_R     15

static char card_path[MAX_CARDS][CFG_PATH_LEN];
static char card_title[MAX_CARDS][64];
static int  card_count;                 // games; the "All games" card comes after them

static void build_cards(void) {
    card_count = 0;
    for (int i = 0; i < g_recent_count && card_count < MAX_CARDS - 1; i++) {
        if (!fs_exists(g_recent[i])) continue;
        snprintf(card_path[card_count], CFG_PATH_LEN, "%s", g_recent[i]);
        games_title_of(g_recent[i], card_title[card_count], sizeof(card_title[0]));
        card_count++;
    }
}

// 13x13 pixel icons drawn inside the circles ('#' = a pixel).
static const char *icon_art[ICON_COUNT][13] = {
    {   "             ",                  // Homebrew: a game pad
        "             ",
        "             ",
        "  #########  ",
        " ########### ",
        "## # #### ###",
        "#   ###### ##",
        "## # #### ###",
        "#############",
        "####     ####",
        " ##       ## ",
        "             ",
        "             " },
    {   "      ###### ",                  // Music: two notes
        "      #    # ",
        "      ###### ",
        "      #    # ",
        "      #    # ",
        "      #    # ",
        "      #    # ",
        "      #    # ",
        "   ####  ####",
        "  #####  ####",
        "  ####    ## ",
        "             ",
        "             " },
    {   "             ",                  // Video: a film strip
        "#############",
        "# # # # # # #",
        "#############",
        "#  ###      #",
        "#  ## ##    #",
        "#  ##   ##  #",
        "#  ## ##    #",
        "#  ###      #",
        "#############",
        "# # # # # # #",
        "#############",
        "             " },
    {   "             ",                  // Files: a folder
        " ####        ",
        "#    #       ",
        "#     ###### ",
        "#############",
        "#           #",
        "#           #",
        "#           #",
        "#           #",
        "#           #",
        "#############",
        "             ",
        "             " },
    {   "             ",                  // Plugins: a puzzle piece
        "     ##      ",
        "    ####     ",
        " ####  ####  ",
        " #        #  ",
        " #        ## ",
        "##        ###",
        "##        ## ",
        " #        #  ",
        " #        #  ",
        " ##########  ",
        "             ",
        "             " },
    {   "      #      ",                  // Settings: a gear
        "  #  ###  #  ",
        "   #######   ",
        "  ###   ###  ",
        "  ##     ##  ",
        " ###     ### ",
        "####     ####",
        " ###     ### ",
        "  ##     ##  ",
        "  ###   ###  ",
        "   #######   ",
        "  #  ###  #  ",
        "      #      " },
    {   "      #      ",                  // Power: the power symbol
        "      #      ",
        "  ##  #  ##  ",
        " #    #    # ",
        "#     #     #",
        "#     #     #",
        "#           #",
        "#           #",
        "#           #",
        " #         # ",
        "  #       #  ",
        "   #######   ",
        "             " },
};

static void draw_art(int i, int cx, int cy, u32 col) {
    for (int y = 0; y < 13; y++)
        for (int x = 0; x < 13; x++)
            if (icon_art[i][y][x] == '#') ui_px_rect(cx - 6 + x, cy - 6 + y, 1, 1, col);
}

static const char *icon_name(int i) {
    return i < ICON_COUNT - 1 ? menu[g_lang][i + 1] : L("Power", "Daya");
}

static void draw_cards(int sel, int focused) {
    int n = card_count + 1;
    int first = sel - 1;                                // keep the selection in the middle
    if (first > n - CARDS_SHOWN) first = n - CARDS_SHOWN;
    if (first < 0) first = 0;
    ui_px_rect(0, 34, 480, 94, COL_BG);
    int x = 24;
    for (int k = first; k < n && k < first + CARDS_SHOWN; k++) {
        int big = k == sel, w = big ? 144 : 108, h = big ? 80 : 60, y = big ? 40 : 50;
        if (k < card_count) {
            icon_load(PIC_CARD0 + k, card_path[k]);
            icon_draw(PIC_CARD0 + k, x, y, w, h);
        } else {                                        // "All games"
            ui_px_rect(x, y, w, 1, COL_LINE); ui_px_rect(x, y + h - 1, w, 1, COL_LINE);
            ui_px_rect(x, y, 1, h, COL_LINE); ui_px_rect(x + w - 1, y, 1, h, COL_LINE);
            for (int d = 0; d < 3; d++)                 // three little "cards" as the icon
                ui_px_rect(x + w / 2 - 22 + d * 16, y + h / 2 - 9, 12, 16, d == 1 ? COL_ACCENT2 : COL_DIM);
        }
        if (big) {                                      // frame around the selected card
            u32 c = focused ? COL_ACCENT : COL_LINE;
            ui_px_rect(x - 4, y - 4, w + 8, 2, c); ui_px_rect(x - 4, y + h + 2, w + 8, 2, c);
            ui_px_rect(x - 4, y - 4, 2, h + 8, c); ui_px_rect(x + w + 2, y - 4, 2, h + 8, c);
        }
        x += w + 16;
    }
    // more cards to the sides
    pspDebugScreenSetXY(1, 10);  ui_color(COL_DIM, COL_BG); printf(first > 0 ? "<" : " ");
    pspDebugScreenSetXY(66, 10); printf(first + CARDS_SHOWN < n ? ">" : " ");

    // title of the selected card
    char info[64];
    const char *title;
    if (sel < card_count) {
        title = card_title[sel];
        const PlayStat *s = stats_find(card_path[sel]);
        snprintf(info, sizeof(info), "%s%s", s ? "" : "",
                 !strncmp(card_path[sel], "ef0", 3) ? L("Internal", "Internal") : "Memory Stick");
        if (s) snprintf(info, sizeof(info), L("Played %dx   %s", "Dimainkan %dx   %s"), s->count,
                        !strncmp(card_path[sel], "ef0", 3) ? L("Internal", "Internal") : "Memory Stick");
    } else {
        title = L("All games", "Semua game");
        snprintf(info, sizeof(info), L("%d games: Internal %d, Memory Stick %d", "%d game: Internal %d, Memory Stick %d"),
                 stats.games_int + stats.games_ms, stats.games_int, stats.games_ms);
    }
    pspDebugScreenSetXY(3, 16); ui_color(focused ? COL_ACCENT2 : COL_TEXT, COL_BG); printf("%-62.62s", title);
    pspDebugScreenSetXY(3, 17); ui_color(COL_DIM, COL_BG); printf("%-62.62s", info);
}

static void draw_icons(int sel, int focused) {
    ui_px_rect(0, ICON_Y - ICON_R - 3, 480, 2 * ICON_R + 6, COL_BG);
    for (int i = 0; i < ICON_COUNT; i++) {
        int cx = 240 + (2 * i - (ICON_COUNT - 1)) * 32, on = focused && i == sel;
        u32 c = on ? COL_ACCENT : COL_LINE;
        for (int a = 0; a < 120; a++) {                 // the round outline
            float r = a * 3.14159265f / 60;
            int px = cx + (int)(sinf(r) * ICON_R), py = ICON_Y + (int)(cosf(r) * ICON_R);
            ui_px_rect(px, py, on ? 2 : 1, on ? 2 : 1, c);
        }
        draw_art(i, cx, ICON_Y, on ? COL_ACCENT2 : COL_DIM);
    }
    // name of the selected icon under the row
    pspDebugScreenSetXY(0, 24); ui_color(COL_TEXT, COL_BG); printf("%*s", 67, "");
    if (focused) {
        const char *name = icon_name(sel);
        int cx = 240 + (2 * sel - (ICON_COUNT - 1)) * 32;
        int col = cx / UI_CELL_W - (int)strlen(name) / 2;
        if (col < 1) col = 1;
        pspDebugScreenSetXY(col, 24); ui_color(COL_ACCENT2, COL_BG); printf("%s", name);
    }
    // what it does, one dim line under the name
    pspDebugScreenSetXY(1, 26); ui_color(COL_DIM, COL_BG);
    if (focused && sel < ICON_COUNT - 1) {
        char d[128];
        snprintf(d, sizeof(d), "%s %s", menu_desc[g_lang][sel + 1][0], menu_desc[g_lang][sel + 1][1]);
        printf("%-65.65s", d);
    } else printf("%-65s", focused ? L("Restart, sleep, shut down, or open the ARK launcher.", "Restart, tidur, matikan, atau buka launcher ARK.") : "");
}

// Nya in the header talks (her mouth moves) while her remark is shown.
static void nya_mouth(int t, int talking) {
    pspDebugScreenSetXY(3, 2);
    ui_color(COL_ACCENT, COL_BG);
    printf("%c", talking && t % 2 ? 'o' : '^');
}

// Nya the NerdCat: an animated ASCII mascot that blinks, talks and swishes
// its tail.
//
//       /\_/\     (ears)
//      ([o]-[o])
//      (  'w'  ) ~
//       u     u

#define QUOTE_COUNT 9
static const char *nya_quotes[LANG_COUNT][QUOTE_COUNT] = {
    {
        "Um, actually...",
        "L+R is USB. Obviously.",
        "*pushes glasses up*",
        "I read the ARK source.",
        "Eject before unplug!",
        "333 MHz? Respectable.",
        "Nya~ (nerdily)",
        "That ISO? Good taste.",
        "Restart fixes it. Trust me.",
    },
    {
        "Ehm, sebenarnya...",
        "L+R itu USB. Jelas dong.",
        "*membetulkan kacamata*",
        "Aku sudah baca kode ARK.",
        "Eject dulu baru cabut!",
        "333 MHz? Lumayan juga.",
        "Nya~ (secara nerd)",
        "ISO itu? Seleramu bagus.",
        "Restart aja. Percaya deh.",
    },
};

static const char *quote_text(int q) { return nya_quotes[g_lang][q % QUOTE_COUNT]; }

static void draw_tip(int i) {
    pspDebugScreenSetXY(1, UI_ROW_STATUS);
    // Tips and Nya's remarks take turns on the status row
    ui_color(COL_ACCENT, COL_BG); printf(i % 2 ? "Nya: " : "Tip: ");
    ui_color(COL_DIM, COL_BG);    printf("%-61.61s", i % 2 ? quote_text(i / 2) : tips[g_lang][(i / 2) % TIP_COUNT]);
}

static void draw_safe_note(void);

static void draw_clock_note(void) {
    ui_note_silent(NOTE(NOTE_WARN, L("Clock reset? Set it in XMB > Settings > Date & Time.",
                              "Jam ter-reset? Atur di XMB > Pengaturan > Tanggal & Waktu.")));
}

// The status row shows, in order of importance: safe mode, a clock reset,
// or the rotating tip.
static void draw_status(int safe_mode, int tip) {
    if (safe_mode) draw_safe_note();
    else if (!ui_clock_ok()) draw_clock_note();
    else draw_tip(tip);
}

static void draw_safe_note(void) {
    ui_note_silent(NOTE(NOTE_WARN, L("Safe mode: auto-start and Memory Stick reconnect were skipped.",
                              "Mode aman: auto-mulai dan sambung ulang Memory Stick dilewati.")));
}

// 3-second countdown, then start the last played game. Any button cancels.
void autostart_last_game(void) {
    char title[64];
    games_title_of(g_recent[0], title, sizeof(title));
    ui_header(L("Auto-start", "Auto-mulai"));
    ui_color(COL_TEXT, COL_BG);
    printf(L(" Starting the last game:\n\n", " Memulai game terakhir:\n\n"));
    ui_color(COL_ACCENT2, COL_BG);
    printf("   %.60s\n", title);
    ui_footer(L("Press any button to cancel", "Tekan tombol apa saja untuk batal"));

    SceCtrlData pad;
    for (int f = 180; f > 0; f--) {
        if (f % 60 == 0) {
            pspDebugScreenSetXY(1, 10);
            ui_color(COL_WARN, COL_BG);
            printf(L("in %d...  ", "dalam %d...  "), f / 60);
        }
        sceCtrlPeekBufferPositive(&pad, 1);
        if (pad.Buttons & 0xFFFF) {             // cancelled: wait for release
            do { sceCtrlPeekBufferPositive(&pad, 1); sceDisplayWaitVblankStart(); }
            while (pad.Buttons & 0xFFFF);
            return;
        }
        sceDisplayWaitVblankStart();
    }
    int r = games_launch_path(g_recent[0]);
    // Only reached if launching failed
    ui_header(L("Auto-start", "Auto-mulai"));
    show_failure(L("Starting the game", "Memulai game"), r);
}

// Same order as menu[]; OPEN_POWER is only reachable through START.
enum { OPEN_GAME, OPEN_HOMEBREW, OPEN_MUSIC, OPEN_VIDEO, OPEN_FILES, OPEN_PLUGINS, OPEN_SETTINGS, OPEN_POWER };

void home_screen(int safe_mode) {
    int row = 0, card = 0, icon = 0;
    int armed = -1;                     // card waiting for its confirming press
    unsigned int armed_key = 0;
    int full = 1, tip = 0, frames = 0, booted = 0;

    refresh_stats();
    build_cards();
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) full = 1;
        // USB was just turned off (here or on another screen): the PC may
        // have added or removed games, apps or plugins.
        if (!usb_is_on() && usb_take_pc_changes()) { refresh_stats(); build_cards(); full = 1; }

        int moved = 0, n = card_count + 1;
        if (p & PSP_CTRL_UP)    { if (row) { row = 0; moved = 2; } }
        if (p & PSP_CTRL_DOWN)  { if (!row) { row = 1; moved = 2; } }
        if (p & PSP_CTRL_LEFT)  { if (row == 0 && card > 0) { card--; moved = 1; } else if (row == 1 && icon > 0) { icon--; moved = 1; } }
        if (p & PSP_CTRL_RIGHT) { if (row == 0 && card < n - 1) { card++; moved = 1; } else if (row == 1 && icon < ICON_COUNT - 1) { icon++; moved = 1; } }
        if (moved) sound_play(SND_MOVE);

        int open = -1, launch = -1;
        if (p & PSP_CTRL_CROSS) {
            if (row == 1) open = OPEN_HOMEBREW + icon;
            else if (card < card_count) launch = card;
            else open = OPEN_GAME;
        }
        if (p & PSP_CTRL_TRIANGLE) open = OPEN_SETTINGS;    // shortcut
        if (p & PSP_CTRL_START)    open = OPEN_POWER;       // shortcut
        if ((p & PSP_CTRL_SQUARE) && card_count > 0) launch = 0;    // continue the last game
        // Never start a game while USB is on: the PC may still be copying.
        if (launch >= 0 && usb_is_on()) {
            ui_note(NOTE(NOTE_WARN, L("USB is on: wait for the PC to finish, then hold L+R.", "USB menyala: tunggu PC selesai, lalu tahan L+R.")));
            launch = -1; armed = -1;
        }
        // A game starts only on a second press of the same button, so a
        // stray press never launches one by accident.
        unsigned int key = p & (PSP_CTRL_CROSS | PSP_CTRL_SQUARE);
        if (launch >= 0 && (armed != launch || armed_key != key)) {
            armed = launch; armed_key = key;
            static char ask[96];
            snprintf(ask, sizeof(ask), L("Start %.40s? Press %s again.", "Mulai %.40s? Tekan %s lagi."),
                     card_title[launch], (key & PSP_CTRL_SQUARE) ? "[]" : "X");
            ui_note_silent(NOTE(NOTE_INFO, ask));
            launch = -1;
        } else if (armed >= 0 && launch < 0 && (p & 0xFFFF)) {
            armed = -1;                                     // any other button cancels
            draw_status(safe_mode, tip);
        }
        if (launch >= 0) {
            armed = -1;
            ui_header(L("Launching", "Menjalankan"));
            ui_color(COL_TEXT, COL_BG);
            printf(" %s\n", card_title[launch]);
            int r = games_launch_path(card_path[launch]);
            show_failure(L("Starting the game", "Memulai game"), r);    // only reached if it failed
            full = 1;
        }
        if (open >= 0) {
            switch (open) {
            case OPEN_GAME:     games_screen(); break;
            case OPEN_HOMEBREW: homebrew_screen(); break;
            case OPEN_MUSIC:    music_screen(); break;
            case OPEN_VIDEO:    video_screen(); break;
            case OPEN_FILES:    files_screen(); break;
            case OPEN_PLUGINS:  plugin_manager_screen(); break;
            case OPEN_SETTINGS: settings_screen(); break;
            case OPEN_POWER:    power_screen(); break;
            }
            // Only Files and Plugins change the counts; rescanning both
            // storages after every screen made the menu slow to come back.
            if (open == OPEN_FILES || open == OPEN_PLUGINS) refresh_stats();
            build_cards();                                  // a game may have been played or moved
            if (card > card_count) card = card_count;
            safe_mode = 0;          // the safe-mode note has been seen
            full = 1;
        }

        if (full) {
            armed = -1;             // a full redraw drops an open start question
            full = moved = 0;
            ui_header(L("Home", "Beranda"));
            ui_no_frame();
            draw_cards(card, row == 0);
            draw_icons(icon, row == 1);
            draw_status(safe_mode, tip);
            ui_footer(L("X open   [] continue   /\\ Settings   START Power",
                        "X buka   [] lanjut   /\\ Pengaturan   START Daya"));
            if (!booted) { app_boot_ok(); booted = 1; }     // the menu is up: startup worked
        } else if (moved) {
            if (row == 0 || moved == 2) draw_cards(card, row == 0);
            if (row == 1 || moved == 2) draw_icons(icon, row == 1);
        }
        ++frames;
        if (frames % 15 == 0) nya_mouth(frames / 15, tip % 2);
        if (armed >= 0) frames = 0;  // the start question stays until answered
        if (frames >= 300) {        // next tip every ~5 s
            frames = 0;
            draw_status(safe_mode, ++tip);
            nya_mouth(0, 0);
        }
        sceDisplayWaitVblankStart();
    }
}
