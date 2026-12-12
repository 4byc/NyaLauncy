// Settings: USB, System Info, Nerd Mode, idle time, game CPU speed,
// auto-start, language and Power.
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <stdio.h>
#include "app.h"
#include "ui.h"
#include "lang.h"
#include "config.h"
#include "sound.h"

#define printf pspDebugScreenPrintf

#define SETTINGS_COUNT 15
enum { SET_USB, SET_INFO, SET_NERD, SET_IDLE, SET_CLOCK, SET_AUTO, SET_BOOT, SET_SOUND, SET_LANG, SET_POWER, SET_DEV, SET_THEME, SET_INTRO, SET_PREVIEW, SET_BACK };

static const char *settings_items[LANG_COUNT][SETTINGS_COUNT] = {
    { "USB Connection", "System Info", "Nerd Mode", "Nap after", "Game CPU speed",
      "Auto-start last game", "Boot into NyaLauncy", "Sound", "Language", "Power", "Developer Mode", "Theme", "Intro", "Game previews", "Back" },
    { "Koneksi USB", "Info Sistem", "Nerd Mode", "Tidur setelah", "Kecepatan CPU game",
      "Auto-mulai game terakhir", "Boot ke NyaLauncy", "Suara", "Bahasa", "Daya", "Mode Developer", "Tema", "Intro", "Preview game", "Kembali" },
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

// ---------- groups ----------
// Settings are split into small groups so no screen is a long list. Each
// group lists item ids from the enum above and ends with Back.
#define GROUP_COUNT 5
enum { GRP_LOOK, GRP_GAME, GRP_SYSTEM, GRP_POWER, GRP_BACK };

static const char *group_names[LANG_COUNT][GROUP_COUNT] = {
    { "Display & Sound", "Games", "System", "Power", "Back" },
    { "Tampilan & Suara", "Game", "Sistem", "Daya", "Kembali" },
};
static const char *group_desc[LANG_COUNT][GROUP_COUNT] = {
    {
        "Sound, language, and when Nya naps.",
        "CPU speed for games and auto-start.",
        "Boot into NyaLauncy, USB, system info, Developer Mode.",
        "ARK launcher, XMB, restart, sleep or shut down.",
        "Back to the main menu.",
    },
    {
        "Suara, bahasa, dan kapan Nya tidur.",
        "Kecepatan CPU game dan auto-mulai.",
        "Boot ke NyaLauncy, USB, info sistem, Mode Developer.",
        "Launcher ARK, XMB, restart, tidur atau matikan.",
        "Kembali ke menu utama.",
    },
};

static const int look_items[]   = { SET_THEME, SET_INTRO, SET_SOUND, SET_PREVIEW, SET_LANG, SET_IDLE, SET_NERD, SET_BACK };
static const int game_items[]   = { SET_CLOCK, SET_AUTO, SET_BACK };
static const int system_items[] = { SET_BOOT, SET_USB, SET_INFO, SET_DEV, SET_BACK };
#define N_ITEMS(a) (int)(sizeof(a) / sizeof(a[0]))

// One group: a short list of settings, changed with X.
static void group_screen(int group, const int *items, int count) {
    UiList list = { 0, 0 };
    int dirty = 1;
    UiNote note = NO_NOTE;
    int clock = arkset_get_clock();
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) dirty = 1;
        if (p & (PSP_CTRL_CIRCLE | PSP_CTRL_TRIANGLE)) return;
        if (ui_list_input(&list, p, count, 0)) { note = NO_NOTE; dirty = 1; }
        if (p & PSP_CTRL_CROSS) {
            switch (items[list.sel]) {
            case SET_BACK:  return;
            case SET_USB:   usb_screen(); break;
            case SET_INFO:  sysinfo_screen(); break;
            case SET_NERD:  nerd_mode_screen(); break;
            case SET_POWER: power_screen(); break;
            case SET_IDLE:  g_idle = (g_idle + 1) % IDLE_COUNT; note = save_setting(); break;
            case SET_AUTO:  g_autostart = !g_autostart; note = save_setting(); break;
            case SET_DEV:   g_dev = !g_dev; note = save_setting(); break;
            case SET_THEME: g_theme = (g_theme + 1) % THEME_COUNT; note = save_setting(); break;
            case SET_INTRO: g_intro = !g_intro; note = save_setting(); break;
            case SET_PREVIEW: g_preview = !g_preview; note = save_setting(); break;
            case SET_SOUND:
                g_sound = !g_sound;
                note = save_setting();
                if (g_sound) sound_play(SND_MEOW);
                break;
            case SET_LANG:  // the note comes out in the new language
                g_lang = g_lang == LANG_ID ? LANG_EN : LANG_ID; note = save_setting(); break;
            case SET_CLOCK: note = change_clock(&clock); break;
            case SET_BOOT:  note = change_boot(); break;
            }
            dirty = 1;
        }
        if (dirty) {
            dirty = 0;
            char label[40];
            ui_header(group_names[g_lang][group]);
            for (int n = 0; n < count; n++) {
                int i = items[n];
                const char *name = settings_items[g_lang][i];
                int s = n == list.sel;
                switch (i) {
                case SET_LANG:  ui_item(s, "%s: %s", name, lang_name(g_lang)); break;
                case SET_IDLE:  ui_item(s, "%s: %s", name, idle_name(g_idle)); break;
                case SET_AUTO:  ui_item(s, "%s: %s", name, g_autostart ? L("On", "Nyala") : L("Off", "Mati")); break;
                case SET_CLOCK: clock_label(clock, label, sizeof(label)); ui_item(s, "%s: %s", name, label); break;
                case SET_SOUND: ui_item(s, "%s: %s", name, g_sound ? L("On", "Nyala") : L("Off", "Mati")); break;
                case SET_THEME: ui_item(s, "%s: %s", name, UI_THEME.name); break;
                case SET_INTRO: ui_item(s, "%s: %s", name, g_intro ? L("On", "Nyala") : L("Off", "Mati")); break;
                case SET_PREVIEW: ui_item(s, "%s: %s", name, g_preview ? L("On", "Nyala") : L("Off", "Mati")); break;
                case SET_DEV:   ui_item(s, "%s: %s", name, g_dev ? L("On", "Nyala") : L("Off", "Mati")); break;
                case SET_BOOT:  ui_item(s, "%s: %s", name, bootmode_is_on() ? L("On", "Nyala") : L("Off", "Mati")); break;
                default:        ui_item(s, "%s", name);
                }
            }
            printf("\n");
            ui_color(COL_DIM, COL_BG);
            printf(" %s\n", settings_desc[g_lang][items[list.sel]]);
            ui_note(note);
            ui_color(COL_TEXT, COL_BG);
            ui_footer(L("X open/change   O back   L+R USB   hold SELECT Nerd Mode",
                        "X buka/ganti   O kembali   L+R USB   tahan SELECT Nerd Mode"));
        }
        sceDisplayWaitVblankStart();
    }
}

void settings_screen(void) {
    UiList list = { 0, 0 };
    int dirty = 1;
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) dirty = 1;
        if (p & (PSP_CTRL_CIRCLE | PSP_CTRL_TRIANGLE)) return;
        if (ui_list_input(&list, p, GROUP_COUNT, 0)) dirty = 1;
        if (p & PSP_CTRL_CROSS) {
            switch (list.sel) {
            case GRP_LOOK:   group_screen(GRP_LOOK, look_items, N_ITEMS(look_items)); break;
            case GRP_GAME:   group_screen(GRP_GAME, game_items, N_ITEMS(game_items)); break;
            case GRP_SYSTEM: group_screen(GRP_SYSTEM, system_items, N_ITEMS(system_items)); break;
            case GRP_POWER:  power_screen(); break;
            case GRP_BACK:   return;
            }
            dirty = 1;
        }
        if (dirty) {
            dirty = 0;
            ui_header(L("Settings", "Pengaturan"));
            for (int i = 0; i < GROUP_COUNT; i++) {
                int sub = i < GRP_POWER;            // opens a group of settings
                ui_item(i == list.sel, sub ? "%-20s >" : "%s", group_names[g_lang][i]);
            }
            printf("\n");
            ui_color(COL_DIM, COL_BG);
            printf(" %s\n", group_desc[g_lang][list.sel]);
            ui_color(COL_TEXT, COL_BG);
            ui_footer(L("X open   O back   L+R USB   hold SELECT Nerd Mode",
                        "X buka   O kembali   L+R USB   tahan SELECT Nerd Mode"));
        }
        sceDisplayWaitVblankStart();
    }
}
