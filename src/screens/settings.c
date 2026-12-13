// Settings: USB, System Info, Nerd Mode, idle time, game CPU speed,
// auto-start, language and Power.
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "ui.h"
#include "lang.h"
#include "config.h"
#include "sound.h"

#define printf ui_printf

#define SETTINGS_COUNT 18
enum { SET_USB, SET_INFO, SET_NERD, SET_IDLE, SET_CLOCK, SET_AUTO, SET_BOOT, SET_SOUND, SET_LANG, SET_POWER, SET_DEV, SET_THEME, SET_INTRO, SET_PREVIEW, SET_MOTION, SET_NCLOCK, SET_TOOLS, SET_BACK };

static const char *settings_items[LANG_COUNT][SETTINGS_COUNT] = {
    { "USB Connection", "System Info", "Nerd Mode", "Nap after", "Game CPU speed",
      "Auto-start last game", "Boot into NyaLauncy", "Sound", "Language", "Power", "Developer Mode", "Theme", "Intro", "Game previews", "Reduce motion", "Nerd clock", "Developer tools", "Back" },
    { "Koneksi USB", "Info Sistem", "Nerd Mode", "Tidur setelah", "Kecepatan CPU game",
      "Auto-mulai game terakhir", "Boot ke NyaLauncy", "Suara", "Bahasa", "Daya", "Mode Developer", "Tema", "Intro", "Preview game", "Kurangi animasi", "Jam Nerd Mode", "Alat developer", "Kembali" },
};
static const char *settings_desc[LANG_COUNT][SETTINGS_COUNT] = {
    {
        "Connect the PSP to your PC. Shortcut: hold L+R on any screen.",
        "Live clocks, memory, storage and battery info.",
        "Big clock and a sleepy Nya. Shortcut: hold SELECT.",
        "How long without input before Nya naps (Nerd Mode). X changes it.",
        "In ARK's SETTINGS.TXT. Lower saves battery. Restart to apply.",
        "When NyaLauncy opens, start the last played game after 3 seconds.",
        "Boot straight into NyaLauncy. Hold SELECT at power-on for the XMB.",
        "Menu sounds and Nya's meow. Volume follows the PSP's buttons.",
        "Switch between English and Bahasa Indonesia.",
        "ARK launcher, XMB, restart, sleep or shut down.",
        "For testing new builds: shows Reload NyaLauncy in Power.",
        "Colors of every screen: Classic, Midnight, Sakura or Matrix.",
        "Nya's short animation when NyaLauncy starts. Any button skips it.",
        "Picture and music of a game when the cursor rests on it, like the XMB.",
        "Fewer animations: the cursor jumps and panels appear at once.",
        "Nerd Mode clock: big digital numbers, or an analog face with hands.",
        "Replay the intro, music log, debug overlay, title cache, sound test.",
        "Back to the main menu.",
    },
    {
        "Sambungkan PSP ke PC. Pintasan: tahan L+R di layar mana pun.",
        "Clock, memori, penyimpanan dan baterai secara langsung.",
        "Jam besar dan Nya yang mengantuk. Pintasan: tahan SELECT.",
        "Berapa lama tanpa tombol sebelum Nya tidur. X untuk mengganti.",
        "Disimpan di SETTINGS.TXT ARK. Lebih rendah = hemat baterai.",
        "Saat NyaLauncy dibuka, mulai game terakhir setelah 3 detik.",
        "PSP langsung masuk NyaLauncy. Tahan SELECT saat menyalakan: XMB.",
        "Suara menu dan meong Nya. Volume ikut tombol volume PSP.",
        "Ganti antara English dan Bahasa Indonesia.",
        "Launcher ARK, XMB, restart, tidur atau matikan.",
        "Untuk tes build baru: tampilkan Muat ulang NyaLauncy di Daya.",
        "Warna semua layar: Classic, Midnight, Sakura atau Matrix.",
        "Animasi singkat Nya saat NyaLauncy dibuka. Tombol apa saja melewatinya.",
        "Gambar dan musik game saat kursor berhenti di game itu, seperti di XMB.",
        "Lebih sedikit animasi: kursor langsung pindah, panel langsung tampil.",
        "Jam di Nerd Mode: angka digital besar, atau jam analog berjarum.",
        "Putar ulang intro, log musik, overlay debug, cache judul, tes suara.",
        "Kembali ke menu utama.",
    },
};

// Game CPU speeds offered; 0 = leave it to ARK
static const int clock_steps[] = { 0, 222, 266, 300, 333 };
#define CLOCK_STEPS (int)(sizeof(clock_steps) / sizeof(clock_steps[0]))

// Saves NYALAUNCY.CFG unless the PC owns the storage over USB.
static UiNote save_setting(void) {
    if (usb_is_on()) {
        cfg_pending = 1;
        return NOTE(NOTE_WARN, L("USB is on: saved when you turn USB off (hold L+R).",
                                 "USB menyala: disimpan saat USB dimatikan (tahan L+R)."));
    }
    if (cfg_save() < 0)
        return NOTE(NOTE_ERROR, L("Could not save the setting.", "Pengaturan gagal disimpan."));
    return NOTE(NOTE_OK, L("Saved.", "Tersimpan."));
}

#define USB_FIRST NOTE(NOTE_WARN, L("USB is on: turn it off (hold L+R) first.", "USB menyala: matikan dulu (tahan L+R)."))
#define NO_ARK    NOTE(NOTE_ERROR, L("ARK's SETTINGS.TXT was not found.", "SETTINGS.TXT ARK tidak ditemukan."))

static UiNote change_clock(int *clock) {
    if (*clock < 0) return NO_ARK;
    if (usb_is_on()) return USB_FIRST;
    int i = 0;
    while (i < CLOCK_STEPS && clock_steps[i] != *clock) i++;
    int next = clock_steps[(i + 1) % CLOCK_STEPS];      // unknown value -> start over
    if (arkset_set_clock(next) < 0)
        return NOTE(NOTE_ERROR, L("Could not save ARK's SETTINGS.TXT.", "SETTINGS.TXT ARK gagal disimpan."));
    *clock = next;
    return NOTE(NOTE_OK, L("Saved. Restart the PSP to apply.", "Tersimpan. Restart PSP agar berlaku."));
}

static UiNote change_boot(void) {
    if (usb_is_on()) return USB_FIRST;
    if (bootmode_is_on()) {
        if (bootmode_uninstall() < 0)
            return NOTE(NOTE_ERROR, L("Could not restore ARK's launcher.", "Gagal mengembalikan launcher ARK."));
        return NOTE(NOTE_OK, L("Off. ARK's own launcher is back. Restart to apply.",
                               "Mati. Launcher ARK kembali. Restart agar berlaku."));
    }
    if (!app_install_path()[0])
        return NOTE(NOTE_ERROR, L("NyaLauncy must be in PSP/GAME/NyaLauncy first.",
                                  "NyaLauncy harus ada di PSP/GAME/NyaLauncy dulu."));
    int r = bootmode_install(app_install_path());
    if (r == -1) return NO_ARK;
    if (r < 0)   return NOTE(NOTE_ERROR, L("Could not install. Nothing was changed for boot.",
                                           "Gagal memasang. Boot tidak diubah."));
    return NOTE(NOTE_OK, L("On. Restart to apply. Hold SELECT at power-on for the XMB.",
                           "Nyala. Restart untuk boot ke NyaLauncy. Tahan SELECT untuk XMB."));
}

static void clock_label(int mhz, char *out, int cap) {
    if (mhz < 0)       snprintf(out, cap, "%s", L("ARK settings not found", "pengaturan ARK tidak ada"));
    else if (mhz == 0) snprintf(out, cap, "%s", L("ARK default", "bawaan ARK"));
    else               snprintf(out, cap, "%d MHz", mhz);
}

// ---------- layout ----------
// Two panes, like the PS5 and Switch settings: categories on the left,
// their settings on the right with the current value right-aligned, and
// the description of the selected setting in a frame underneath.
// Left/Right (or X/O) move between the panes.
enum { CAT_LOOK, CAT_SOUND, CAT_GAMES, CAT_NYA, CAT_SYSTEM, CAT_POWER, CAT_COUNT };

static const char *cat_names[LANG_COUNT][CAT_COUNT] = {
    { "Appearance", "Sound", "Games", "Nya & sleep", "System", "Power" },
    { "Tampilan", "Suara", "Game", "Nya & tidur", "Sistem", "Daya" },
};
static const char *cat_desc[LANG_COUNT][CAT_COUNT] = {
    { "Theme, language, intro and animations.", "Menu sounds and game previews.",
      "CPU speed for games and auto-start.", "When Nya naps, and Nerd Mode.",
      "Boot into NyaLauncy, USB, system info, Developer Mode. NyaLauncy " NYA_VERSION ".", "ARK launcher, XMB, restart, sleep or shut down." },
    { "Tema, bahasa, intro dan animasi.", "Suara menu dan preview game.",
      "Kecepatan CPU game dan auto-mulai.", "Kapan Nya tidur, dan Nerd Mode.",
      "Boot ke NyaLauncy, USB, info sistem, Mode Developer. NyaLauncy " NYA_VERSION ".", "Launcher ARK, XMB, restart, tidur atau matikan." },
};

static const int look_items[]   = { SET_THEME, SET_LANG, SET_INTRO, SET_MOTION };
static const int sound_items[]  = { SET_SOUND, SET_PREVIEW };
static const int game_items[]   = { SET_CLOCK, SET_AUTO };
static const int nya_items[]    = { SET_IDLE, SET_NCLOCK, SET_NERD };
static const int system_items[] = { SET_BOOT, SET_USB, SET_INFO, SET_DEV, SET_TOOLS };
#define N_ITEMS(a) (int)(sizeof(a) / sizeof(a[0]))
static const struct { const int *items; int count; } cats[CAT_COUNT] = {
    { look_items, N_ITEMS(look_items) }, { sound_items, N_ITEMS(sound_items) },
    { game_items, N_ITEMS(game_items) }, { nya_items, N_ITEMS(nya_items) },
    { system_items, N_ITEMS(system_items) }, { NULL, 0 },
};

#define LEFT_W   18                     // category text, columns 1..18
#define RIGHT_C  22                     // settings text, columns 22..65
#define RIGHT_W  44
#define PANE_TOP 5
#define PANE_BOT 11                     // frames on rows 4 and 12: room for 6 rows
#define DESC_ROW 15                     // description, framed rows 14..17
#define ABOUT_TOP 20                    // the About card, framed rows 19..27

// A small card under the settings: Nya, the version and where to find help.
static void draw_about(void) {
    static const char *face[3] = { " /\\_/\\ ", "( o.o )", " > ^ < " };
    for (int i = 0; i < 3; i++) {
        pspDebugScreenSetXY(3, ABOUT_TOP + 1 + i);
        ui_color(COL_ACCENT, COL_BG); printf("%s", face[i]);
    }
    pspDebugScreenSetXY(14, ABOUT_TOP);
    ui_color(COL_TITLE, COL_BG); printf("NyaLauncy " NYA_VERSION);
    pspDebugScreenSetXY(14, ABOUT_TOP + 1);
    ui_color(COL_DIM, COL_BG);
    printf("%s", L("A cozy launcher for the PSP Go, made for ARK.",
                   "Launcher santai untuk PSP Go, dibuat untuk ARK."));
    pspDebugScreenSetXY(14, ABOUT_TOP + 3);
    printf("%s", L("Hold SELECT: Nerd  L+R: USB  L+R+SELECT: screenshot",
                   "Tahan SELECT: Nerd  L+R: USB  L+R+SELECT: screenshot"));
    pspDebugScreenSetXY(14, ABOUT_TOP + 4);
    printf("%s", L("Help and updates: github.com/4byc/NyaLauncy",
                   "Bantuan dan update: github.com/4byc/NyaLauncy"));
    pspDebugScreenSetXY(14, ABOUT_TOP + 6);
    ui_color(COL_LINE, COL_BG);
    printf("%s", L("Free software, GPL-3.0. Never touches the firmware.",
                   "Software bebas, GPL-3.0. Tidak menyentuh firmware."));
    ui_color(COL_TEXT, COL_BG);
    ui_frame(0, ABOUT_TOP - 1, UI_COLS - 1, ABOUT_TOP + 7, L("About", "Tentang"));
}

static const char *on_off(int v) { return v ? L("On", "Nyala") : L("Off", "Mati"); }

// The current value of a setting, or "" for ones that open a screen.
static const char *value_of(int item, int clock, char *buf, int cap) {
    switch (item) {
    case SET_THEME:   return UI_THEME.name;
    case SET_LANG:    return lang_name(g_lang);
    case SET_INTRO:   return on_off(g_intro);
    case SET_MOTION:  return on_off(g_motion);
    case SET_NCLOCK:  return g_nclock ? L("Analog", "Analog") : L("Digital", "Digital");
    case SET_SOUND:   return on_off(g_sound);
    case SET_PREVIEW: return on_off(g_preview);
    case SET_CLOCK:   clock_label(clock, buf, cap); return buf;
    case SET_AUTO:    return on_off(g_autostart);
    case SET_IDLE:    return idle_name(g_idle);
    case SET_BOOT:    return on_off(bootmode_is_on());
    case SET_DEV:     return on_off(g_dev);
    default:          return ">";
    }
}

static UiNote activate(int item, int *clock) {
    switch (item) {
    case SET_USB:     usb_screen(); return NO_NOTE;
    case SET_INFO:    sysinfo_screen(); return NO_NOTE;
    case SET_NERD:    nerd_mode_screen(); return NO_NOTE;
    case SET_IDLE:    g_idle = (g_idle + 1) % IDLE_COUNT; return save_setting();
    case SET_AUTO:    g_autostart = !g_autostart; return save_setting();
    case SET_DEV:     g_dev = !g_dev; return save_setting();
    case SET_TOOLS:
        if (!g_dev) return NOTE(NOTE_WARN, L("Turn on Developer Mode first.", "Nyalakan Mode Developer dulu."));
        dev_tools_screen(); return NO_NOTE;
    case SET_THEME:   g_theme = (g_theme + 1) % THEME_COUNT; return save_setting();
    case SET_INTRO:   g_intro = !g_intro; return save_setting();
    case SET_MOTION:  g_motion = !g_motion; return save_setting();
    case SET_NCLOCK:  g_nclock = !g_nclock; return save_setting();
    case SET_PREVIEW: g_preview = !g_preview; return save_setting();
    case SET_SOUND: {
        g_sound = !g_sound;
        UiNote n = save_setting();
        if (g_sound) sound_play(SND_MEOW);
        return n;
    }
    case SET_LANG:    g_lang = g_lang == LANG_ID ? LANG_EN : LANG_ID; return save_setting();
    case SET_CLOCK:   return change_clock(clock);
    case SET_BOOT:    return change_boot();
    }
    return NO_NOTE;
}

void settings_screen(void) {
    int cat = 0, sel = 0, pane = 0, dirty = 1;
    int clock = arkset_get_clock();
    UiNote note = NO_NOTE;
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) dirty = 1;
        int n = cats[cat].count;
        if (pane == 0) {
            if (p & (PSP_CTRL_CIRCLE | PSP_CTRL_TRIANGLE)) return;
            if (p & PSP_CTRL_UP)   { cat = (cat + CAT_COUNT - 1) % CAT_COUNT; sel = 0; note = NO_NOTE; sound_play(SND_MOVE); dirty = 1; }
            if (p & PSP_CTRL_DOWN) { cat = (cat + 1) % CAT_COUNT; sel = 0; note = NO_NOTE; sound_play(SND_MOVE); dirty = 1; }
            if (p & (PSP_CTRL_CROSS | PSP_CTRL_RIGHT)) {
                if (cat == CAT_POWER) power_screen();
                else pane = 1;
                dirty = 1;
            }
        } else {
            if (p & (PSP_CTRL_CIRCLE | PSP_CTRL_LEFT)) { pane = 0; note = NO_NOTE; dirty = 1; }
            if (p & PSP_CTRL_UP)   { sel = (sel + n - 1) % n; note = NO_NOTE; sound_play(SND_MOVE); dirty = 1; }
            if (p & PSP_CTRL_DOWN) { sel = (sel + 1) % n; note = NO_NOTE; sound_play(SND_MOVE); dirty = 1; }
            if (p & PSP_CTRL_CROSS) { note = activate(cats[cat].items[sel], &clock); dirty = 1; }
        }
        if (dirty) {
            dirty = 0;
            n = cats[cat].count;            // the category may have just changed
            ui_header(L("Settings", "Pengaturan"));
            ui_no_frame();
            for (int i = 0; i < CAT_COUNT; i++) {
                if (i == cat && pane == 1) {        // the open category, while its settings have focus
                    pspDebugScreenSetXY(1, PANE_TOP + i);
                    ui_color(COL_ACCENT2, COL_BG);
                    printf("   %-*.*s", LEFT_W - 3, LEFT_W - 3, cat_names[g_lang][i]);
                } else ui_item_at(1, PANE_TOP + i, LEFT_W, i == cat, cat_names[g_lang][i]);
            }
            const char *desc;
            if (cat == CAT_POWER) {
                pspDebugScreenSetXY(RIGHT_C, PANE_TOP);
                ui_color(COL_DIM, COL_BG);
                printf("%s", L("X opens Power.", "X membuka Daya."));
                desc = cat_desc[g_lang][cat];
            } else {
                for (int i = 0; i < n; i++) {
                    int item = cats[cat].items[i];
                    char buf[32], row[64];
                    const char *v = value_of(item, clock, buf, sizeof(buf));
                    int name_w = RIGHT_W - 3 - (int)strlen(v) - 1;
                    snprintf(row, sizeof(row), "%-*.*s %s", name_w, name_w, settings_items[g_lang][item], v);
                    ui_item_at(RIGHT_C, PANE_TOP + i, RIGHT_W, pane == 1 && i == sel, row);
                }
                desc = pane == 1 ? settings_desc[g_lang][cats[cat].items[sel]] : cat_desc[g_lang][cat];
            }
            pspDebugScreenSetXY(2, DESC_ROW);
            ui_color(COL_TEXT, COL_BG);
            printf("%-63.63s", desc);
            ui_frame(0, PANE_TOP - 1, LEFT_W + 1, PANE_BOT + 1, L("Categories", "Kategori"));
            ui_frame(RIGHT_C - 1, PANE_TOP - 1, UI_COLS - 1, PANE_BOT + 1, cat_names[g_lang][cat]);
            ui_frame(0, DESC_ROW - 1, UI_COLS - 1, DESC_ROW + 2, NULL);
            draw_about();
            ui_note(note);
            ui_footer(pane == 0 ? L("X open   O back", "X buka   O kembali")
                                : L("X change   O categories", "X ganti   O kategori"));
        }
        sceDisplayWaitVblankStart();
    }
}
