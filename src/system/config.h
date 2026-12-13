// Settings saved in NYALAUNCY.CFG next to the launcher's EBOOT.PBP:
// language, idle time before Nerd Mode, recently played and favorite games,
// and play statistics.
#ifndef CONFIG_H
#define CONFIG_H

#define RECENT_MAX 5
#define FAV_MAX    96               // pinned games and favorite songs together
#define STATS_MAX  64
#define CFG_PATH_LEN 256
#define CFG_TEXT_MAX 24576      // largest NYALAUNCY.CFG we read or write

typedef struct {
    char path[CFG_PATH_LEN];
    int  count;                 // times played
    int  last;                  // date last played as YYYYMMDD
} PlayStat;

enum { IDLE_OFF, IDLE_30S, IDLE_1MIN, IDLE_5MIN, IDLE_COUNT };

extern int  g_idle;                              // IDLE_* option
extern int  g_autostart;                         // 1 = start the last game when NyaLauncy opens
extern int  g_theme;                             // color theme, 0 = Classic
extern int  g_intro;                             // 1 = startup intro on
extern int  g_preview;                           // 1 = game music preview on
extern int  g_motion;                            // 1 = reduce motion (fewer animations)
extern int  g_mvol, g_mbass, g_mtreble;          // music volume 0..10, tone -3..+3
extern int  g_nclock;                            // Nerd Mode clock: 0 digital, 1 analog
extern int  g_sound;                             // 1 = menu sound effects on
extern int  g_dev;                               // 1 = Developer Mode (shows Reload NyaLauncy)
extern char g_recent[RECENT_MAX][CFG_PATH_LEN];  // most recent first
extern int  g_recent_count;
extern char g_fav[FAV_MAX][CFG_PATH_LEN];        // pinned games
extern int  g_fav_count;
extern PlayStat g_stats[STATS_MAX];              // most recently played first
extern int  g_stats_count;
extern int  g_last_seen;                         // last plausible date seen, YYYYMMDD (0 = none)

// Clock sanity. The PSP's clock resets when the battery runs completely flat.
// A date is plausible if it is not before CLOCK_MIN_DATE and not earlier than
// the last plausible date NyaLauncy saw.
#define CLOCK_MIN_DATE 20240101
int  clock_plausible(int today, int last_seen);
// Records `today` as seen if it is plausible and newer. Returns 1 if it
// changed (so the caller knows the config needs saving).
int  clock_remember(int today);

// Text format (config_core.c, host-testable): parse modifies `text`;
// format returns the length, or -1 if `cap` is too small.
void cfg_parse(char *text);
int  cfg_format(char *buf, int cap);

// Finds the config file next to the launcher and loads it (falling back to
// NYALAUNCY.BAK if the file is missing or empty).
void cfg_init(const char *self_path);

// Writes all settings. Returns <0 on failure.
int  cfg_save(void);
// Settings changed while USB was on are saved when USB turns off (usb.c).
extern int cfg_pending;

// Puts `path` at the top of the recently played list (in memory only).
void recent_add(const char *path);

// Position of `path` in the recent list, or -1.
int  recent_index(const char *path);

// Favorites. fav_toggle returns 1 if `path` is now pinned, 0 if unpinned,
// -1 if the list is full.
int  fav_index(const char *path);
int  fav_toggle(const char *path);

// Play statistics. stats_record counts one more play on `date` (YYYYMMDD);
// the least recently played entry is dropped when the list is full.
// A game moved: points its recent, favorite and statistics entries at the new
// path. Returns how many entries changed.
int  cfg_rename_path(const char *from, const char *to);

const PlayStat *stats_find(const char *path);
void stats_record(const char *path, int date);

// Frames without input before Nerd Mode opens; 0 = never.
int  idle_frames(void);
const char *idle_name(int option);

#endif
