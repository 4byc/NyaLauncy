// NyaLauncy - Compact Launcher for PSP Go (runs on ARK CFW)
//
// Startup: find where we live, load settings, decide on safe mode, reach the
// real Memory Stick, auto-start the last game, then show the main menu.
#include <pspkernel.h>
#include "version.h"
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspiofilemgr.h>
#include <string.h>
#include <stdio.h>
#include "app.h"
#include "ui.h"
#include "sound.h"
#include "lang.h"
#include "config.h"
#include "intro.h"
#include "fsutil.h"

PSP_MODULE_INFO("NyaLauncy", 0, NYA_MAJOR, NYA_MINOR);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define printf ui_printf

// ---------- exit callback (HOME button) ----------
static int exit_callback(int a, int b, void *c) { usb_disable(); sceKernelExitGame(); return 0; }
static int callback_thread(SceSize args, void *argp) {
    int cbid = sceKernelCreateCallback("Exit Callback", exit_callback, NULL);
    sceKernelRegisterExitCallback(cbid);
    sceKernelSleepThreadCB();
    return 0;
}
static void setup_callbacks(void) {
    int thid = sceKernelCreateThread("cb_thread", callback_thread, 0x11, 0xFA0, 0, 0);
    if (thid >= 0) sceKernelStartThread(thid, 0, 0);
}

// ---------- where we live ----------
static char self_path[APP_PATH_LEN] = "";
static char self_dir[64] = "";
static char install_path[APP_PATH_LEN] = "";   // PSP/GAME/<dir>/EBOOT.PBP
static char run_marker[APP_PATH_LEN] = "";

const char *app_self_path(void)    { return self_path; }
const char *app_self_dir(void)     { return self_dir; }
const char *app_install_path(void) { return install_path; }

static void set_self(const char *argv0) {
    snprintf(self_path, sizeof(self_path), "%s", argv0);

    if (bootmode_running_as_launcher()) {
        // Started by ARK as its launcher (VBOOT.PBP): keep using the PSP/GAME
        // install for settings, so both ways of starting share them.
        static const char *installs[] = {
            "ef0:/PSP/GAME/NyaLauncy/EBOOT.PBP",
            "ms0:/PSP/GAME/NyaLauncy/EBOOT.PBP",
        };
        for (int i = 0; i < 2 && !install_path[0]; i++)
            if (fs_exists(installs[i])) snprintf(install_path, sizeof(install_path), "%s", installs[i]);
        snprintf(self_dir, sizeof(self_dir), "NyaLauncy");
    } else {
        snprintf(install_path, sizeof(install_path), "%s", argv0);
    }

    const char *base = install_path[0] ? install_path : self_path;
    char tmp[APP_PATH_LEN];
    snprintf(tmp, sizeof(tmp), "%s", base);
    char *slash = strrchr(tmp, '/');
    if (!slash) return;
    *slash = '\0';
    snprintf(run_marker, sizeof(run_marker), "%s/NYALAUNCY.RUN", tmp);
    char *dir = strrchr(tmp, '/');
    if (dir && !self_dir[0]) snprintf(self_dir, sizeof(self_dir), "%s", dir + 1);
}

// ---------- safe start ----------
void app_boot_ok(void) {
    if (run_marker[0]) sceIoRemove(run_marker);
}

static void mark_starting(void) {
    if (!run_marker[0]) return;
    SceUID fd = sceIoOpen(run_marker, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
    if (fd >= 0) { sceIoWrite(fd, "1", 1); sceIoClose(fd); }
}

// Safe mode when the last start never reached the menu, or R is held now.
static int want_safe_mode(void) {
    SceCtrlData pad;
    sceCtrlPeekBufferPositive(&pad, 1);
    if (pad.Buttons & PSP_CTRL_RTRIGGER) return 1;
    return run_marker[0] && fs_exists(run_marker);
}

int main(int argc, char *argv[]) {
    setup_callbacks();
    ui_init();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    if (argc > 0 && argv[0]) set_self(argv[0]);
    const char *mark = argc > 1 && argv[1] ? argv[1] : "";

    int safe = want_safe_mode();
    mark_starting();
    cfg_init(install_path[0] ? install_path : self_path);

    // Remember today's date while the clock looks right, so a clock reset
    // (flat battery) can be noticed later. Saved at most once a day.
    if (clock_remember(ui_today())) cfg_save();

    if (!safe) {
        // Boot into NyaLauncy: re-arm it after a one-time "Restart to XMB",
        // and keep the installed copy in step with an updated PSP/GAME copy.
        bootmode_resume_if_paused();
        if (install_path[0]) bootmode_refresh(install_path);

        // Running as ARK's launcher from an older copy: install the newer
        // PSP/GAME copy and restart into it (once - afterwards they are equal).
        if (bootmode_running_as_launcher() && install_path[0] &&
            strcmp(mark, MARK_RELOAD) != 0 && !fs_same(install_path, self_path) &&
            fs_copy(install_path, self_path) == 0) {
            ui_header("");
            ui_color(COL_DIM, COL_BG);
            printf(L("Updating NyaLauncy...\n", "Memperbarui NyaLauncy...\n"));
            app_boot_ok();
            reload_self(MARK_RELOAD);
        }

        // Opened from the XMB on internal storage, ms0: may point back at ef0:.
        // Restart once as a Memory Stick app so the real Memory Stick shows up
        // (see start_eboot). If that fails we simply carry on without it.
        if (!mark[0] && !strncmp(self_path, "ef0", 3) && ms0_is_alias()) {
            ui_header("");
            ui_color(COL_DIM, COL_BG);
            printf(L("Connecting the Memory Stick...\n", "Menghubungkan Memory Stick...\n"));
            app_boot_ok();          // a deliberate restart is not a crash
            reload_self(MARK_MS);
        }

        // Auto-start the last game, unless the user just picked Reload
        if (g_autostart && g_recent_count > 0 && strcmp(mark, MARK_RELOAD) != 0 &&
            fs_exists(g_recent[0])) {
            app_boot_ok();
            autostart_last_game();
        }
    }

    sound_init();
    if (!safe && !mark[0]) intro_play();
    sound_play(SND_MEOW);       // Nya says hi
    home_screen(safe);          // never returns
    return 0;
}
