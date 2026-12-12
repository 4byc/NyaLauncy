// Home: the main menu with its dashboard (counts, storage and battery bars),
// item descriptions, rotating tips, Nya the NerdCat, and auto-start.
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <psppower.h>
#include <string.h>
#include <stdio.h>
#include "app.h"
#include "ui.h"
#include "icon.h"
#include "lang.h"
#include "config.h"
#include "fsutil.h"

#define printf ui_printf

// ---------- main menu ----------
// Only the things used most live on the main menu; everything else is in
// Settings, with button shortcuts shown in the footer.
#define MENU_COUNT 6
static const char *menu[LANG_COUNT][MENU_COUNT] = {
    { "Game", "Homebrew", "Music", "Files", "Plugins", "Settings" },
    { "Game", "Homebrew", "Musik", "File",  "Plugin",  "Pengaturan" },
};

static const char *menu_desc[LANG_COUNT][MENU_COUNT][2] = {
    {
        { "Play your ISO/CSO/ZSO games from the internal",  "storage or the Memory Stick." },
        { "Launch homebrew, PS1 and PSN games from",        "PSP/GAME on any storage." },
        { "Play the MP3s in MUSIC. It keeps playing while",  "you browse; START in Music stops it." },
        { "Copy, move and delete files; back up or delete", "save data. No PC needed." },
        { "Turn ARK plugins on or off. Changes apply after", "a restart." },
        { "Display & Sound, Games, System (USB, boot, info)", "and Power. Shortcut: /\\" },
    },
    {
        { "Mainkan game ISO/CSO/ZSO dari memori internal",  "atau Memory Stick." },
        { "Jalankan homebrew, game PS1 dan PSN dari",       "PSP/GAME di penyimpanan mana pun." },
        { "Putar MP3 di folder MUSIC. Tetap jalan saat",      "kamu menjelajah; START di Musik menghentikan." },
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
#define PANEL_X  27         // right panel text, inside its frame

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

static void storage_bar(int y, const char *label, const char *dev, const char *missing) {
    u32 total, freem;
    char suffix[24];
    if (storage_mb(dev, &total, &freem) < 0 || total == 0) {
        pspDebugScreenSetXY(PANEL_X, y);
        ui_color(COL_DIM, COL_BG);
        printf("%-9s%s", label, missing);
        return;
    }
    int pct = (int)((u64)(total - freem) * 100 / total);
    snprintf(suffix, sizeof(suffix), L("%u.%uG free", "%u.%uG sisa"),
             (unsigned)(freem / 1024), (unsigned)(freem % 1024 * 10 / 1024));
    ui_bar(PANEL_X, y, label, pct, suffix, 0);
}

static void draw_panel(void) {
    ui_frame(PANEL_X - 2, 4, UI_COLS - 1, 15, NULL);
    int y = 5;
    pspDebugScreenSetXY(PANEL_X, y++); ui_section(L("Library", "Koleksi"));
    pspDebugScreenSetXY(PANEL_X, y++);
    ui_color(COL_TEXT, COL_BG); printf("%-10s%3d  ", "Game", stats.games_int + stats.games_ms);
    ui_color(COL_DIM, COL_BG);  printf("(INT %d / MS %d)", stats.games_int, stats.games_ms);
    pspDebugScreenSetXY(PANEL_X, y++);
    ui_color(COL_TEXT, COL_BG); printf("%-10s%3d", "Homebrew", stats.homebrew);
    pspDebugScreenSetXY(PANEL_X, y++);
    ui_color(COL_TEXT, COL_BG); printf("%-10s%3d  ", "Plugin", stats.plugins_on);
    ui_color(COL_DIM, COL_BG);  printf(L("on / %d off", "on / %d off"), stats.plugins_off);

    y++;
    pspDebugScreenSetXY(PANEL_X, y++); ui_section(L("Storage & Power", "Penyimpanan & Daya"));
    storage_bar(y++, "Internal", "ef0:", L("not available", "tidak tersedia"));
    // When NyaLauncy runs from internal storage the real Memory Stick is not
    // visible (ms0: points back to internal), so only show it when it is real.
    if (!ms0_is_alias())
        storage_bar(y++, "M.Stick", "ms0:", L("not found: reinsert M2", "tak terbaca: cek kartu M2"));

}

// "Continue" card, like the Steam Deck: the last played game with its
// picture; Square starts it. Rows 20..29.
#define CARD_TOP 20
#define CARD_BOT 29
static void draw_continue(void) {
    if (!last_title[0]) return;
    const char *path = g_recent[0];
    icon_load(PIC_ICON0, path);
    icon_draw(PIC_ICON0, 14, CARD_TOP * 8 + 10, 108, 60);
    int x = 20, y = CARD_TOP + 2;
    pspDebugScreenSetXY(x, y);
    ui_color(COL_ACCENT2, COL_BG); printf("%-45.45s", last_title);
    const PlayStat *s = stats_find(path);
    pspDebugScreenSetXY(x, y + 2);
    ui_color(COL_DIM, COL_BG);
    if (s) printf(L("Played %dx, last on %04d-%02d-%02d", "Dimainkan %dx, terakhir %04d-%02d-%02d"),
                  s->count, s->last / 10000, s->last / 100 % 100, s->last % 100);
    pspDebugScreenSetXY(x, y + 3);
    printf("%-45.45s", !strncmp(path, "ef0", 3) ? L("Internal storage", "Penyimpanan internal")
                                                  : L("Memory Stick", "Memory Stick"));
    pspDebugScreenSetXY(x, y + 5);
    ui_color(COL_ACCENT2, COL_BG); printf("[]");
    ui_color(COL_TEXT, COL_BG);    printf(L(" Continue", " Lanjutkan"));
    ui_frame(0, CARD_TOP, UI_COLS - 1, CARD_BOT, L("Continue", "Lanjutkan"));
}

static void draw_menu(int sel) {
    // Menu in its own frame on the left
    for (int i = 0; i < MENU_COUNT; i++)
        ui_item_at(1, 5 + i, MENU_W - 2, i == sel, menu[g_lang][i]);
    ui_frame(0, 4, MENU_W - 1, 5 + MENU_COUNT, "Menu");

    // Description of the selected item, framed, titled with its name
    pspDebugScreenSetXY(0, 16);
    ui_color(COL_BG, COL_BG); printf("%-67s", "");
    pspDebugScreenSetXY(2, 17);
    ui_color(COL_TEXT, COL_BG); printf("%-63.63s", menu_desc[g_lang][sel][0]);
    pspDebugScreenSetXY(2, 18);
    ui_color(COL_DIM, COL_BG);  printf("%-63.63s", menu_desc[g_lang][sel][1]);
    ui_frame(0, 16, UI_COLS - 1, 19, NULL);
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
// Nya sits under the menu: blinks, swishes her tail, and her mouth moves
// while one of her remarks is on the status row.
static void draw_nya(int t, int talking) {
    const int x = 4, y = 12;
    const char *eye = t % 16 == 15 ? "-" : "o";
    pspDebugScreenSetXY(x, y);
    ui_color(COL_ACCENT, COL_BG);  printf(" /\\_/\\");
    pspDebugScreenSetXY(x, y + 1);
    ui_color(COL_TEXT, COL_BG);    printf("( ");
    ui_color(COL_ACCENT2, COL_BG); printf("%s.%s", eye, eye);
    ui_color(COL_TEXT, COL_BG);    printf(" )");
    pspDebugScreenSetXY(x, y + 2);
    printf(" > ");
    ui_color(COL_ACCENT, COL_BG);  printf("%c", talking && t % 2 ? 'o' : '^');
    ui_color(COL_TEXT, COL_BG);    printf(" < ");
    ui_color(COL_DIM, COL_BG);     printf(t / 2 % 2 ? "~ " : " ~");
}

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
enum { OPEN_GAME, OPEN_HOMEBREW, OPEN_MUSIC, OPEN_FILES, OPEN_PLUGINS, OPEN_SETTINGS, OPEN_POWER };

void home_screen(int safe_mode) {
    UiList list = { 0, 0 };
    int full = 1, nav = 0, tip = 0, frames = 0, booted = 0;

    refresh_stats();
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) full = 1;
        // USB was just turned off (here or on another screen): the PC may
        // have added or removed games, apps or plugins.
        if (!usb_is_on() && usb_take_pc_changes()) { refresh_stats(); full = 1; }
        if (ui_list_input(&list, p & (PSP_CTRL_UP | PSP_CTRL_DOWN), MENU_COUNT, 0)) nav = 1;
        int open = -1;
        if (p & PSP_CTRL_CROSS)    open = list.sel;
        if (p & PSP_CTRL_TRIANGLE) open = OPEN_SETTINGS;    // shortcut
        if (p & PSP_CTRL_START)    open = OPEN_POWER;       // shortcut
        if ((p & PSP_CTRL_SQUARE) && last_title[0]) {     // continue the last game
            ui_header(L("Launching", "Menjalankan"));
            ui_color(COL_TEXT, COL_BG);
            printf(" %s\n", last_title);
            int r = games_launch_path(g_recent[0]);
            show_failure(L("Starting the game", "Memulai game"), r);    // only reached if it failed
            full = 1;
        }
        if (open >= 0) {
            switch (open) {
            case OPEN_GAME:     games_screen(); break;
            case OPEN_HOMEBREW: homebrew_screen(); break;
            case OPEN_MUSIC:    music_screen(); break;
            case OPEN_FILES:    files_screen(); break;
            case OPEN_PLUGINS:  plugin_manager_screen(); break;
            case OPEN_SETTINGS: settings_screen(); break;
            case OPEN_POWER:    power_screen(); break;
            }
            // Only Files and Plugins change the counts; rescanning both
            // storages after every screen made the menu slow to come back.
            if (open == OPEN_FILES || open == OPEN_PLUGINS) refresh_stats();
            safe_mode = 0;          // the safe-mode note has been seen
            full = 1;
        }

        if (full) {
            full = nav = 0;
            ui_header(L("Home", "Beranda"));
            ui_no_frame();
            draw_panel();
            draw_continue();
            draw_nya(frames / 15, tip % 2);
            draw_menu(list.sel);
            draw_status(safe_mode, tip);
            ui_footer(L("X open   /\\ Settings   START Power",
                        "X buka   /\\ Pengaturan   START Daya"));
            if (!booted) { app_boot_ok(); booted = 1; }     // the menu is up: startup worked
        } else if (nav) {
            nav = 0;
            draw_menu(list.sel);    // only the menu and description change
        }
        ++frames;
        if (frames % 15 == 0) draw_nya(frames / 15, tip % 2);

        if (frames >= 300) {        // next tip every ~5 s
            frames = 0;
            draw_status(safe_mode, ++tip);
        }
        sceDisplayWaitVblankStart();
    }
}
