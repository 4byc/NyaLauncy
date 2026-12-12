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
#include "lang.h"
#include "config.h"
#include "fsutil.h"

#define printf pspDebugScreenPrintf

// ---------- main menu ----------
// Only the things used most live on the main menu; everything else is in
// Settings, with button shortcuts shown in the footer.
#define MENU_COUNT 5
static const char *menu[LANG_COUNT][MENU_COUNT] = {
    { "Game", "Homebrew", "Files", "Plugins", "Settings" },
    { "Game", "Homebrew", "File",  "Plugin",  "Pengaturan" },
};

static const char *menu_desc[LANG_COUNT][MENU_COUNT][2] = {
    {
        { "Play your ISO/CSO/ZSO games from the internal",  "storage or the Memory Stick." },
        { "Launch homebrew, PS1 and PSN games from",        "PSP/GAME on any storage." },
        { "Copy, move and delete files; back up or delete", "save data. No PC needed." },
        { "Turn ARK plugins on or off. Changes apply after", "a restart." },
        { "Display & Sound, Games, System (USB, boot, info)", "and Power. Shortcut: /\\" },
    },
    {
        { "Mainkan game ISO/CSO/ZSO dari memori internal",  "atau Memory Stick." },
        { "Jalankan homebrew, game PS1 dan PSN dari",       "PSP/GAME di penyimpanan mana pun." },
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
    ui_frame(PANEL_X - 2, 4, UI_COLS - 1, 15, L("Status", "Status"));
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
    if (last_title[0]) {            // Square starts it right away
        pspDebugScreenSetXY(PANEL_X, y);
        ui_color(COL_TEXT, COL_BG);    printf("%-10s", L("Last", "Terakhir"));
        ui_color(COL_ACCENT2, COL_BG); printf("%-24.24s", last_title);
        ui_color(COL_DIM, COL_BG);     printf(" []");
    }
    y++;

    y++;
    pspDebugScreenSetXY(PANEL_X, y++); ui_section(L("Storage & Power", "Penyimpanan & Daya"));
    storage_bar(y++, "Internal", "ef0:", L("not available", "tidak tersedia"));
    // When NyaLauncy runs from internal storage the real Memory Stick is not
    // visible (ms0: points back to internal), so only show it when it is real.
    if (!ms0_is_alias())
        storage_bar(y++, "M.Stick", "ms0:", L("not found: reinsert M2", "tak terbaca: cek kartu M2"));
    if (scePowerIsBatteryExist()) {
        // Time left from the battery itself (minutes, <0 while unknown or charging)
        char left[16] = "";
        int mins = scePowerGetBatteryLifeTime();
        if (scePowerIsBatteryCharging()) snprintf(left, sizeof(left), "%s", L("charging", "dicas"));
        else if (mins > 0) snprintf(left, sizeof(left), L("%dh%02dm left", "sisa %dj%02dm"), mins / 60, mins % 60);
        char pad[16];
        snprintf(pad, sizeof(pad), "%-12s", left);     // clear a longer old text
        ui_bar(PANEL_X, y, L("Battery", "Baterai"), scePowerGetBatteryLifePercent(), pad, 1);
    }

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
    ui_frame(0, 16, UI_COLS - 1, 19, menu[g_lang][sel]);
}

// Nya the NerdCat: an animated ASCII mascot that blinks, talks and swishes
// its tail.
//
//       /\_/\     (ears)
//      ([o]-[o])
//      (  'w'  ) ~
//       u     u
#define NYA_X 46
#define NYA_Y 22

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

// t advances every quarter second
static void draw_nya(unsigned int t, int talking) {
    int blink = (t % 16) == 15;
    int talk  = talking && (t % 2);
    int swish = (t / 2) % 2;
    const char *eye = blink ? "[-]" : "[o]";

    pspDebugScreenSetXY(NYA_X, NYA_Y);
    ui_color(COL_ACCENT, COL_BG);  printf("     /\\_/\\         ");

    pspDebugScreenSetXY(NYA_X, NYA_Y + 1);
    ui_color(COL_TEXT, COL_BG);    printf("    (");
    ui_color(COL_ACCENT2, COL_BG); printf("%s-%s", eye, eye);
    ui_color(COL_TEXT, COL_BG);    printf(")        ");

    pspDebugScreenSetXY(NYA_X, NYA_Y + 2);
    ui_color(COL_TEXT, COL_BG);    printf("    (  '");
    ui_color(COL_ACCENT, COL_BG);  printf("%c", talk ? 'o' : 'w');
    ui_color(COL_TEXT, COL_BG);    printf("'  ) ");
    ui_color(COL_DIM, COL_BG);     printf(swish ? "~   " : " ~  ");

    pspDebugScreenSetXY(NYA_X, NYA_Y + 3);
    ui_color(COL_TEXT, COL_BG);    printf("     u     u       ");
    ui_color(COL_TEXT, COL_BG);
}

//   .------------------------.
//   | Um, actually...         >
//   '------------------------'
#define BUBBLE_X    20
#define BUBBLE_W    24
#define BUBBLE_TEXT (BUBBLE_W - 1)      // characters visible inside the bubble

static const char *quote_text(int q) { return nya_quotes[g_lang][q % QUOTE_COUNT]; }

// Only the text line; long remarks scroll like a news ticker.
static void draw_bubble_text(int q, int offset) {
    ui_color(COL_TEXT, COL_BG);
    ui_marquee(BUBBLE_X + 2, NYA_Y + 1, BUBBLE_TEXT, quote_text(q), offset);
}

static void draw_bubble(int q) {
    const int x = BUBBLE_X, y = NYA_Y, w = BUBBLE_W;
    ui_color(COL_LINE, COL_BG);
    pspDebugScreenSetXY(x, y);     printf(".");
    for (int i = 0; i < w; i++) printf("-");
    printf(".");
    pspDebugScreenSetXY(x, y + 1); printf("|");
    pspDebugScreenSetXY(x + w + 1, y + 1); printf(">");
    pspDebugScreenSetXY(x, y + 2); printf("'");
    for (int i = 0; i < w; i++) printf("-");
    printf("'");
    draw_bubble_text(q, 0);
}

// How long (in frames) a remark stays up: short ones 4 s, long ones until
// they have scrolled all the way through once.
#define SCROLL_DELAY 60     // frames before scrolling starts
#define SCROLL_STEP  8      // frames per character
static int quote_frames(int q) {
    int len = (int)strlen(quote_text(q));
    if (len <= BUBBLE_TEXT) return 240;
    return SCROLL_DELAY + (len + 3) * SCROLL_STEP + 60;
}

static void draw_tip(int i) {
    pspDebugScreenSetXY(1, UI_ROW_STATUS);
    ui_color(COL_ACCENT, COL_BG); printf("Tip: ");
    ui_color(COL_DIM, COL_BG);    printf("%-61.61s", tips[g_lang][i % TIP_COUNT]);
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
enum { OPEN_GAME, OPEN_HOMEBREW, OPEN_FILES, OPEN_PLUGINS, OPEN_SETTINGS, OPEN_POWER };

void home_screen(int safe_mode) {
    UiList list = { 0, 0 };
    int full = 1, nav = 0, tip = 0, frames = 0, booted = 0;
    int quote = 0, qframes = 0;
    unsigned int ticks = 0;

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
            case OPEN_FILES:    files_screen(); break;
            case OPEN_PLUGINS:  plugin_manager_screen(); break;
            case OPEN_SETTINGS: settings_screen(); break;
            case OPEN_POWER:    power_screen(); break;
            }
            // Only Files and Plugins change the counts; rescanning both
            // storages after every screen made the menu slow to come back.
            if (open == OPEN_FILES || open == OPEN_PLUGINS) refresh_stats();
            qframes = 0;            // the language may have changed: restart the remark
            safe_mode = 0;          // the safe-mode note has been seen
            full = 1;
        }

        unsigned int t = ticks / 15;        // animation step every quarter second
        int talking = qframes < 120;        // Nya talks for 2 s after each new remark
        if (full) {
            full = nav = 0;
            ui_header(L("Home", "Beranda"));
            ui_no_frame();
            draw_panel();
            draw_menu(list.sel);
            draw_status(safe_mode, tip);
            ui_footer(L("X open   /\\ Settings   START Power",
                        "X buka   /\\ Pengaturan   START Daya"));
            draw_bubble(quote);
            draw_nya(t, talking);
            if (!booted) { app_boot_ok(); booted = 1; }     // the menu is up: startup worked
        } else if (nav) {
            nav = 0;
            draw_menu(list.sel);    // only the menu and description change
        }
        ++frames;
        ++ticks;
        if (ticks % 15 == 0)        // animate Nya
            draw_nya(ticks / 15, qframes < 120);

        // Nya's remarks: short ones stay 4 s, long ones scroll through once
        if (++qframes >= quote_frames(quote)) {
            qframes = 0;
            draw_bubble(++quote);
        } else if (qframes > SCROLL_DELAY && qframes % SCROLL_STEP == 0 &&
                   (int)strlen(quote_text(quote)) > BUBBLE_TEXT) {
            draw_bubble_text(quote, (qframes - SCROLL_DELAY) / SCROLL_STEP);
        }
        if (frames >= 300) {        // next tip every ~5 s
            frames = 0;
            draw_status(safe_mode, ++tip);
        }
        sceDisplayWaitVblankStart();
    }
}
