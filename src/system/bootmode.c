// Boot into NyaLauncy: install it as ARK's custom launcher, the same way
// psp5 does it.
//
// ARK replaces the XMB with PSP/SAVEDATA/ARK_01234/VBOOT.PBP when the
// "launcher" line of its SETTINGS.TXT is on. Installing:
//   1. ARK's own VBOOT.PBP is kept as VBOOT_ARKMENU.PBP (only the first time)
//   2. NyaLauncy's EBOOT.PBP is copied to VBOOT.PBP
//   3. "launcher" is turned on in SETTINGS.TXT
// Uninstalling reverses this. Holding SELECT while the PSP turns on skips
// ARK's settings (and so the launcher) and boots the normal XMB.
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <string.h>
#include <stdio.h>
#include "app.h"
#include "ui.h"
#include "fsutil.h"
#include "isoinfo_core.h"

static char dir[64], vboot[96], arkmenu[96];

// ARK's folder is where SETTINGS.TXT lives.
static int find_ark(void) {
    const char *s = arkset_path();
    if (!s) return -1;
    snprintf(dir, sizeof(dir), "%s", s);
    char *slash = strrchr(dir, '/');
    if (!slash) return -1;
    *slash = '\0';
    snprintf(vboot, sizeof(vboot), "%s/VBOOT.PBP", dir);
    snprintf(arkmenu, sizeof(arkmenu), "%s/VBOOT_ARKMENU.PBP", dir);
    return 0;
}

static int pbp_read(void *ctx, unsigned int off, void *buf, unsigned int len) {
    SceUID fd = *(SceUID *)ctx;
    if (sceIoLseek32(fd, off, PSP_SEEK_SET) != (int)off) return -1;
    return sceIoRead(fd, buf, len);
}

// 1 if the PBP at path is a copy of NyaLauncy (its PARAM.SFO title). Such a
// file must never be kept as ARK's own menu.
static int is_nyalauncy(const char *path) {
    SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0);
    if (fd < 0) return 0;
    char title[64] = "";
    int r = pbp_get_info(pbp_read, &fd, title, sizeof(title), NULL, 0);
    sceIoClose(fd);
    return r == 0 && !strcmp(title, "NyaLauncy");
}

int bootmode_running_as_launcher(void) {
    const char *self = app_self_path();
    const char *slash = strrchr(self, '/');
    return slash && !strcasecmp(slash + 1, "VBOOT.PBP");
}

int bootmode_is_on(void) {
    if (find_ark() < 0) return 0;
    return fs_exists(arkmenu) && arkset_get_launcher() == 1;
}

// ARK's own menu: the kept original once NyaLauncy is installed.
const char *bootmode_ark_menu(void) {
    if (find_ark() < 0) return NULL;
    if (fs_exists(arkmenu) && !is_nyalauncy(arkmenu)) return arkmenu;
    if (!bootmode_running_as_launcher() && fs_exists(vboot) && !is_nyalauncy(vboot)) return vboot;
    return NULL;
}

// `src` is NyaLauncy's EBOOT.PBP in PSP/GAME.
int bootmode_install(const char *src) {
    if (find_ark() < 0) return -1;
    if (!fs_exists(src)) return -2;
    // Keep ARK's own menu only; a NyaLauncy copy in VBOOT.PBP is not ARK's menu.
    if (!fs_exists(arkmenu) && fs_exists(vboot) && !is_nyalauncy(vboot) && fs_copy(vboot, arkmenu) < 0) return -3;
    if (fs_copy(src, vboot) < 0) return -4;
    if (arkset_set_launcher(1) < 0) return -5;
    return 0;
}

int bootmode_uninstall(void) {
    if (find_ark() < 0) return -1;
    if (arkset_set_launcher(0) < 0) return -2;
    if (fs_exists(arkmenu)) {
        if (is_nyalauncy(arkmenu)) {        // a wrong backup: never put it back as ARK's menu
            sceIoRemove(arkmenu);
            return 0;
        }
        if (fs_copy(arkmenu, vboot) < 0) return -3;      // ARK's menu back in place
        sceIoRemove(arkmenu);
    }
    return 0;
}

// After NyaLauncy in PSP/GAME was updated, refresh the installed copy.
int bootmode_refresh(const char *src) {
    if (!bootmode_is_on() || bootmode_running_as_launcher()) return 0;
    if (fs_same(src, vboot)) return 0;
    return fs_copy(src, vboot) < 0 ? -1 : 1;
}

// One boot into the XMB: launcher off now, back on next time NyaLauncy opens.
int bootmode_pause(void) {
    if (find_ark() < 0) return -1;
    return arkset_set_launcher(0);
}

int bootmode_resume_if_paused(void) {
    if (find_ark() < 0 || !fs_exists(arkmenu)) return 0;     // not installed
    if (arkset_get_launcher() == 1) return 0;
    return arkset_set_launcher(1) < 0 ? -1 : 1;
}
