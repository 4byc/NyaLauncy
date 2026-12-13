// Screens and launcher-wide helpers shared between the source files.
#ifndef APP_H
#define APP_H

#define APP_PATH_LEN 256

// argv[1] given to a restarted NyaLauncy, telling it why it was restarted:
//   MARK_MS     - automatic restart to reach the real Memory Stick (never repeated)
//   MARK_RELOAD - the user picked Reload (skip auto-start of the last game)
#define MARK_MS     "nya-ms"
#define MARK_RELOAD "nya-reload"

// main.c: where this EBOOT.PBP lives
const char *app_self_path(void);   // e.g. ef0:/PSP/GAME/NyaLauncy/EBOOT.PBP, or ARK's VBOOT.PBP
const char *app_self_dir(void);    // e.g. NyaLauncy (hidden from the homebrew list)
// The PSP/GAME copy of NyaLauncy; settings live next to it even when
// NyaLauncy runs as ARK's launcher. Empty if it cannot be found.
const char *app_install_path(void);

// bootmode.c: boot into NyaLauncy as ARK's custom launcher (see bootmode.c)
int  bootmode_running_as_launcher(void);
int  bootmode_is_on(void);
const char *bootmode_ark_menu(void);   // ARK's own menu EBOOT, or NULL
int  bootmode_install(const char *src);
int  bootmode_uninstall(void);
int  bootmode_refresh(const char *src);
int  bootmode_pause(void);             // next boot goes to the XMB once
int  bootmode_resume_if_paused(void);

// Safe start: a marker file is written when NyaLauncy starts and removed once
// the main menu is up. If the marker is still there on the next start, the
// previous start crashed or froze, and NyaLauncy starts in safe mode.
void app_boot_ok(void);

// power.c
int  start_eboot(const char *path, const char *arg1);   // as a Memory Stick app
int  reload_self(const char *mark);
void show_failure(const char *what, int code);
void power_screen(void);

// devtools.c / games.c
void dev_tools_screen(void);
int  games_forget_titles(void);         // <0 if it could not (USB on)

// homebrew.c
void homebrew_screen(void);
int  homebrew_count(void);

// settings.c
void settings_screen(void);

// files.c: file manager and save data manager
void files_screen(void);
void music_screen(void);
void video_screen(void);

// home.c
void home_screen(int safe_mode);    // main menu; never returns
void autostart_last_game(void);

#endif
