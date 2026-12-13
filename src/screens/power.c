// Power: reload NyaLauncy, open ARK's launcher, exit to the XMB, restart,
// sleep or shut down. Also the helpers that start another EBOOT.
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <psppower.h>
#include <string.h>
#include <stdio.h>
#include "app.h"
#include "ui.h"
#include "sound.h"
#include "player.h"
#include "config.h"
#include "lang.h"
#include "sctrl.h"
#include "fsutil.h"

#define printf ui_printf

// Starts an EBOOT as a Memory Stick app (apitype 0x141), even from the PSP Go
// internal storage. Started as an internal-storage app (0x152) the system
// redirects ms0: to ef0: and the real Memory Stick becomes invisible; ARK's
// own launcher does the same when "Redirect ms0 to ef0" is off.
int start_eboot(const char *path, const char *arg1) {
    usb_disable();
    static char args[APP_PATH_LEN + 16];
    int n = strlen(path) + 1, m = arg1 ? strlen(arg1) + 1 : 0;
    if (n + m > (int)sizeof(args)) return -1;
    memcpy(args, path, n);
    if (m) memcpy(args + n, arg1, m);           // becomes argv[1]
    player_stop();
    LoadExecParam param;
    memset(&param, 0, sizeof(param));
    param.size = sizeof(param);
    param.args = n + m;
    param.argp = args;
    param.key  = "game";
    return sctrlKernelLoadExecVSHWithApitype(APITYPE_MS2, path, &param);
}

int reload_self(const char *mark) {
    if (!app_self_path()[0]) return -1;
    return start_eboot(app_self_path(), mark);
}

void show_failure(const char *what, int code) {
    ui_color(COL_BAD, COL_BG);
    printf(L("\n%s failed (code 0x%08X).\n", "\n%s gagal (kode 0x%08X).\n"), what, code);
    ui_color(COL_TEXT, COL_BG);
    printf(L("Make sure ARK CFW is active.\n", "Pastikan CFW ARK aktif.\n"));
    ui_wait_button();
}

// When NyaLauncy is ARK's launcher, leaving for the XMB would only bring
// NyaLauncy back (ARK swaps the XMB for the launcher), so this item restarts
// into the XMB once instead.
static const char *xmb_item(void) {
    return bootmode_is_on() ? L("Restart to XMB", "Restart ke XMB") : L("Exit to XMB", "Keluar ke XMB");
}
static const char *xmb_desc(void) {
    return bootmode_is_on()
        ? L("Restart once into the XMB. Boot into NyaLauncy stays on.",
            "Restart sekali ke XMB. Boot ke NyaLauncy tetap aktif.")
        : L("Close NyaLauncy and return to the XMB.", "Tutup NyaLauncy dan kembali ke XMB.");
}

#define POWER_COUNT 7
enum { PW_RELOAD, PW_ARK, PW_XMB, PW_RESTART, PW_SLEEP, PW_OFF, PW_BACK };
static const char *power_items[LANG_COUNT][POWER_COUNT] = {
    { "Reload NyaLauncy", "Open ARK launcher", "Exit to XMB", "Restart PSP", "Sleep", "Shut down", "Back" },
    { "Muat ulang NyaLauncy", "Buka launcher ARK", "Keluar ke XMB", "Restart PSP", "Tidur", "Matikan", "Kembali" },
};
static const char *power_desc[LANG_COUNT][POWER_COUNT] = {
    {
        "Restart this launcher. Use it after copying a new version.",
        "ARK's own menu: file browser, FTP, Recovery and more.",
        "Close NyaLauncy and return to the XMB.",
        "Reboot the PSP. Plugin changes take effect.",
        "Put the PSP to sleep. Press the power switch to wake it.",
        "Turn the PSP off completely.",
        "Back to the main menu.",
    },
    {
        "Mulai ulang launcher ini. Pakai setelah menyalin versi baru.",
        "Menu bawaan ARK: file browser, FTP, Recovery dan lainnya.",
        "Tutup NyaLauncy dan kembali ke XMB.",
        "Nyalakan ulang PSP. Perubahan plugin jadi berlaku.",
        "Tidurkan PSP. Geser tombol power untuk membangunkan.",
        "Matikan PSP sepenuhnya.",
        "Kembali ke menu utama.",
    },
};

static const char *item_name(int i) {
    return i == PW_XMB ? xmb_item() : power_items[g_lang][i];
}

static void run(int item) {
    usb_disable();
    player_stop();                  // a playing song can stall leaving NyaLauncy
    switch (item) {
    case PW_RELOAD:
        ui_header(L("Power", "Daya"));
        printf(L("Reloading NyaLauncy...\n", "Memuat ulang NyaLauncy...\n"));
        // Running as ARK's launcher: pick up a newer copy from PSP/GAME first
        if (bootmode_running_as_launcher() && app_install_path()[0] &&
            !fs_same(app_install_path(), app_self_path()))
            fs_copy(app_install_path(), app_self_path());
        show_failure(L("Reload", "Muat ulang"), reload_self(MARK_RELOAD));
        break;
    case PW_ARK: {
        ui_header(L("Power", "Daya"));
        const char *ark = bootmode_ark_menu();
        if (!ark) {
            ui_color(COL_BAD, COL_BG);
            printf(L("ARK's launcher was not found in PSP/SAVEDATA/ARK_01234.\n",
                     "Launcher ARK tidak ditemukan di PSP/SAVEDATA/ARK_01234.\n"));
            ui_wait_button();
        } else {
            printf(L("Opening the ARK launcher...\n", "Membuka launcher ARK...\n"));
            show_failure(L("Opening", "Membuka"), start_eboot(ark, NULL));
        }
        break;
    }
    case PW_XMB:
        if (bootmode_is_on()) {
            int r = bootmode_pause();
            if (r < 0) {
                ui_header(L("Power", "Daya"));
                show_failure(L("Updating ARK's SETTINGS.TXT", "Mengubah SETTINGS.TXT ARK"), r);
                break;
            }
            scePowerRequestColdReset(0);
        } else {
            sceKernelExitGame();
        }
        break;
    case PW_RESTART: scePowerRequestColdReset(0); break;
    case PW_SLEEP:   scePowerRequestSuspend(); break;
    case PW_OFF:     scePowerRequestStandby(); break;
    }
}

// A clear "we are leaving" screen before the PSP restarts or exits: what
// happens, a bar that runs out in about 2 s, and O to stay. Returns 1 to go.
static int leaving(int item) {
    const char *what, *why;
    switch (item) {
    case PW_XMB:
        what = bootmode_is_on() ? L("Restarting into the XMB", "Restart ke XMB") : L("Going to the XMB", "Ke XMB");
        why  = bootmode_is_on() ? L("The PSP restarts once into the XMB. NyaLauncy opens again on the next boot.",
                                    "PSP restart sekali ke XMB. NyaLauncy terbuka lagi di boot berikutnya.")
                                : L("NyaLauncy closes and the XMB opens.", "NyaLauncy ditutup dan XMB terbuka.");
        break;
    case PW_RESTART: what = L("Restarting the PSP", "Restart PSP"); why = ""; break;
    case PW_OFF:     what = L("Shutting down", "Mematikan PSP");   why = ""; break;
    default: return 1;
    }
    ui_header(L("Power", "Daya"));
    ui_no_frame();
    pspDebugScreenSetXY(4, 12); ui_color(COL_ACCENT2, COL_BG); printf("%s...", what);
    pspDebugScreenSetXY(4, 14); ui_color(COL_TEXT, COL_BG);    printf("%.60s", why);
    if (player_active()) {
        pspDebugScreenSetXY(4, 15); ui_color(COL_DIM, COL_BG);
        printf("%s", L("The music stops.", "Musik akan berhenti."));
    }
    ui_footer(L("O stay", "O batal"));
    const int total = 120;                              // ~2 s
    for (int f = 0; f <= total; f++) {
        unsigned int p = ui_read_pressed();
        if (p & (PSP_CTRL_CIRCLE | UI_REDRAW)) return 0;
        int w = 380 * (total - f) / total;
        ui_px_rect(48, 140, 384, 6, COL_BG);
        ui_px_rect(48, 140, 384, 1, COL_LINE); ui_px_rect(48, 145, 384, 1, COL_LINE);
        ui_px_rect(50, 142, w, 2, COL_ACCENT);
        sceDisplayWaitVblankStart();
    }
    return 1;
}

// What the PSP is doing right now, under the menu: battery, both storages
// and the song, so you know before you restart or shut down.
static void draw_status(void) {
    const int y0 = 15;
    pspDebugScreenSetXY(1, y0);
    ui_section(L("Right now", "Saat ini"));
    char suf[40] = "";
    int pct = scePowerGetBatteryLifePercent();
    int mins = scePowerGetBatteryLifeTime();
    // On the charger the PSP reports a nonsense time left, so only trust
    // it on battery, and only when it is a sane number (under 24 h)
    if (scePowerIsBatteryCharging()) snprintf(suf, sizeof(suf), "%s", L("charging", "mengisi"));
    else if (scePowerIsPowerOnline()) snprintf(suf, sizeof(suf), "%s", L("on the charger", "di charger"));
    else if (mins > 0 && mins < 24 * 60) snprintf(suf, sizeof(suf), L("%d h %02d min left", "sisa %d j %02d mnt"), mins / 60, mins % 60);
    ui_bar(2, y0 + 2, L("Battery", "Baterai"), pct, suf, 1);
    u32 t, f;
    if (storage_mb("ef0:", &t, &f) == 0 && t) {
        snprintf(suf, sizeof(suf), L("%u MB free", "%u MB kosong"), (unsigned)f);
        ui_bar(2, y0 + 3, "Internal", (int)((t - f) * 100ULL / t), suf, 0);
    }
    if (!ms0_is_alias() && storage_mb("ms0:", &t, &f) == 0 && t) {
        snprintf(suf, sizeof(suf), L("%u MB free", "%u MB kosong"), (unsigned)f);
        ui_bar(2, y0 + 4, "MS", (int)((t - f) * 100ULL / t), suf, 0);
    }
    pspDebugScreenSetXY(2, y0 + 6);
    int cur = player_current();
    if (cur >= 0) {
        char title[48];
        player_title(cur, title, sizeof(title));
        ui_color(COL_DIM, COL_BG);    printf("%-9s", L("Music", "Musik"));
        ui_color(COL_ACCENT2, COL_BG); printf("%s%.44s", player_paused() ? "|| " : "> ", title);
    } else {
        ui_color(COL_DIM, COL_BG);
        printf("%-9s%s", L("Music", "Musik"), L("off", "mati"));
    }
    ui_color(COL_TEXT, COL_BG);
}

void power_screen(void) {
    UiList list = { 0, 0 };
    int dirty = 1, armed = -1;      // armed = item waiting for confirmation
    // Reload NyaLauncy is only for testing new builds, so it is listed only
    // in Developer Mode. `first` is the first item shown.
    const int first = g_dev ? PW_RELOAD : PW_ARK;
    const int shown = POWER_COUNT - first;
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) dirty = 1;
        if (p & PSP_CTRL_CIRCLE) return;
        if (ui_list_input(&list, p, shown, 0)) { armed = -1; dirty = 1; }
        if (p & PSP_CTRL_CROSS) {
            int sel = first + list.sel;
            if (sel == PW_BACK) return;
            // Nothing leaves while USB is on: the PC may still be copying.
            if (usb_is_on()) { armed = -1; sound_play(SND_ERROR); dirty = 1; continue; }
            int needs_confirm = sel >= PW_RESTART || (sel == PW_XMB && bootmode_is_on());
            if (needs_confirm && armed != sel) {
                armed = sel;        // ask once more before restart/sleep/off
            } else {
                armed = -1;
                if (leaving(sel)) run(sel);
            }
            dirty = 1;
        }

        if (dirty) {
            dirty = 0;
            ui_header(L("Power", "Daya"));
            int cur = first + list.sel;
            for (int i = first; i < POWER_COUNT; i++)
                ui_item(i == cur, "%s", item_name(i));
            printf("\n");
            ui_color(COL_DIM, COL_BG);
            printf(" %s\n", cur == PW_XMB ? xmb_desc() : power_desc[g_lang][cur]);
            ui_color(COL_TEXT, COL_BG);
            draw_status();
            static char confirm[80];
            if (armed >= 0) {
                snprintf(confirm, sizeof(confirm), L("Press X again to confirm: %s.", "Tekan X sekali lagi untuk: %s."),
                         item_name(armed));
                ui_note(NOTE(NOTE_WARN, confirm));
            } else if (usb_is_on()) {
                ui_note(NOTE(NOTE_WARN, L("USB is on: eject on your PC, then hold L+R first.",
                                          "USB menyala: eject di PC, lalu tahan L+R dulu.")));
            }
            ui_footer(L("X select   O back", "X pilih   O kembali"));
        }
        sceDisplayWaitVblankStart();
    }
}
