// Settings in memory and the NYALAUNCY.CFG text format. No PSP dependencies,
// so it can be unit-tested on a PC (see tests/test_config_core.c).
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "config.h"
#include "lang.h"

int  g_idle = IDLE_1MIN;
int  g_autostart = 0;
int  g_sound = 1;
int  g_theme = 0;
int  g_intro = 1;
int  g_preview = 1;
int  g_motion = 0;
int  g_nclock = 0;
int  g_dev = 0;
int  g_mvol = 10, g_mbass = 0, g_mtreble = 0;
char g_recent[RECENT_MAX][CFG_PATH_LEN];
int  g_recent_count = 0;
char g_fav[FAV_MAX][CFG_PATH_LEN];
int  g_fav_count = 0;
PlayStat g_stats[STATS_MAX];
int  g_stats_count = 0;
int  g_last_seen = 0;

// File format, one "key=value" per line; unknown keys and bad values are
// ignored, so an old or damaged file still loads whatever it can:
//   lang=en | id
//   idle=0..3
//   autostart=0 | 1
//   sound=0 | 1
//   theme=0..3      color theme (ui.h), 0 = Classic
//   dev=0 | 1
//   recent=ef0:/ISO/Game.iso          (up to RECENT_MAX, newest first)
//   fav=ef0:/ISO/Game.iso             (up to FAV_MAX)
//   stat=COUNT,YYYYMMDD,ef0:/ISO/Game.iso   (up to STATS_MAX, newest first)
//   seen=YYYYMMDD                     (last plausible date, for clock checks)
static void parse_stat(const char *val) {
    if (g_stats_count >= STATS_MAX) return;
    const char *c1 = strchr(val, ',');
    const char *c2 = c1 ? strchr(c1 + 1, ',') : NULL;
    if (!c2 || !c2[1]) return;
    int count = atoi(val), date = atoi(c1 + 1);
    if (count <= 0) return;
    PlayStat *s = &g_stats[g_stats_count++];
    s->count = count;
    s->last = date;
    snprintf(s->path, CFG_PATH_LEN, "%s", c2 + 1);
}

static void parse_line(char *line) {
    char *eq = strchr(line, '=');
    if (!eq) return;
    *eq = '\0';
    const char *key = line, *val = eq + 1;
    if (!strcmp(key, "lang")) {
        g_lang = !strcmp(val, "id") ? LANG_ID : LANG_EN;
    } else if (!strcmp(key, "idle")) {
        int v = atoi(val);
        if (v >= 0 && v < IDLE_COUNT) g_idle = v;
    } else if (!strcmp(key, "autostart")) {
        g_autostart = atoi(val) != 0;
    } else if (!strcmp(key, "dev")) {
        g_dev = atoi(val) != 0;
    } else if (!strcmp(key, "sound")) {
        g_sound = atoi(val) != 0;
    } else if (!strcmp(key, "mvol")) {
        int v = atoi(val);
        if (v >= 0 && v <= 10) g_mvol = v;
    } else if (!strcmp(key, "mbass")) {
        int v = atoi(val);
        if (v >= -3 && v <= 3) g_mbass = v;
    } else if (!strcmp(key, "mtreble")) {
        int v = atoi(val);
        if (v >= -3 && v <= 3) g_mtreble = v;
    } else if (!strcmp(key, "nclock")) {
        g_nclock = atoi(val) != 0;
    } else if (!strcmp(key, "motion")) {
        g_motion = atoi(val) != 0;
    } else if (!strcmp(key, "preview")) {
        g_preview = atoi(val) != 0;
    } else if (!strcmp(key, "intro")) {
        g_intro = atoi(val) != 0;
    } else if (!strcmp(key, "theme")) {
        g_theme = atoi(val);
        if (g_theme < 0 || g_theme >= 4) g_theme = 0;         // THEME_COUNT
    } else if (!strcmp(key, "recent") && g_recent_count < RECENT_MAX && val[0]) {
        snprintf(g_recent[g_recent_count++], CFG_PATH_LEN, "%s", val);
    } else if (!strcmp(key, "fav") && g_fav_count < FAV_MAX && val[0] && fav_index(val) < 0) {
        snprintf(g_fav[g_fav_count++], CFG_PATH_LEN, "%s", val);
    } else if (!strcmp(key, "seen")) {
        g_last_seen = atoi(val);
    } else if (!strcmp(key, "stat")) {
        parse_stat(val);
    }
}

void cfg_parse(char *text) {
    char *line = text;
    while (line && *line) {
        char *next = strpbrk(line, "\r\n");
        if (next) { *next++ = '\0'; while (*next == '\r' || *next == '\n') next++; }
        parse_line(line);
        line = next;
    }
}

// Appends to buf; returns the new length, or -1 once it no longer fits.
static int add(char *buf, int cap, int len, const char *fmt, const char *a, int x, int y) {
    if (len < 0) return -1;
    int n = snprintf(buf + len, cap - len, fmt, a, x, y);
    return (n < 0 || len + n >= cap) ? -1 : len + n;
}

int cfg_format(char *buf, int cap) {
    int len = snprintf(buf, cap, "lang=%s\nidle=%d\nautostart=%d\nsound=%d\ntheme=%d\nintro=%d\npreview=%d\nmotion=%d\nnclock=%d\ndev=%d\nseen=%d\nmvol=%d\nmbass=%d\nmtreble=%d\n",
                       g_lang == LANG_ID ? "id" : "en", g_idle, g_autostart, g_sound, g_theme, g_intro, g_preview, g_motion, g_nclock, g_dev, g_last_seen,
                       g_mvol, g_mbass, g_mtreble);
    if (len >= cap) return -1;
    for (int i = 0; i < g_recent_count; i++) len = add(buf, cap, len, "recent=%s\n", g_recent[i], 0, 0);
    for (int i = 0; i < g_fav_count; i++)    len = add(buf, cap, len, "fav=%s\n", g_fav[i], 0, 0);
    for (int i = 0; i < g_stats_count; i++) {
        if (len < 0) break;
        int n = snprintf(buf + len, cap - len, "stat=%d,%d,%s\n",
                         g_stats[i].count, g_stats[i].last, g_stats[i].path);
        len = (n < 0 || len + n >= cap) ? -1 : len + n;
    }
    return len;
}

// ---------- recently played ----------
int recent_index(const char *path) {
    for (int i = 0; i < g_recent_count; i++)
        if (!strcmp(g_recent[i], path)) return i;
    return -1;
}

void recent_add(const char *path) {
    int i = recent_index(path);
    if (i < 0) i = g_recent_count < RECENT_MAX ? g_recent_count++ : RECENT_MAX - 1;
    for (; i > 0; i--) memcpy(g_recent[i], g_recent[i - 1], CFG_PATH_LEN);
    snprintf(g_recent[0], CFG_PATH_LEN, "%s", path);
}

// ---------- favorites ----------
int fav_index(const char *path) {
    for (int i = 0; i < g_fav_count; i++)
        if (!strcmp(g_fav[i], path)) return i;
    return -1;
}

int fav_toggle(const char *path) {
    int i = fav_index(path);
    if (i >= 0) {                                    // unpin: close the gap
        for (; i < g_fav_count - 1; i++) memcpy(g_fav[i], g_fav[i + 1], CFG_PATH_LEN);
        g_fav_count--;
        return 0;
    }
    if (g_fav_count >= FAV_MAX) return -1;
    snprintf(g_fav[g_fav_count++], CFG_PATH_LEN, "%s", path);
    return 1;
}

// ---------- play statistics ----------
const PlayStat *stats_find(const char *path) {
    for (int i = 0; i < g_stats_count; i++)
        if (!strcmp(g_stats[i].path, path)) return &g_stats[i];
    return NULL;
}

void stats_record(const char *path, int date) {
    PlayStat s = { "", 0, date };
    int i;
    for (i = 0; i < g_stats_count; i++)
        if (!strcmp(g_stats[i].path, path)) break;
    if (i < g_stats_count) s = g_stats[i];           // existing entry
    else if (g_stats_count < STATS_MAX) i = g_stats_count++;
    else i = STATS_MAX - 1;                          // full: drop the oldest
    for (; i > 0; i--) g_stats[i] = g_stats[i - 1];  // move to the front
    snprintf(s.path, CFG_PATH_LEN, "%s", path);
    s.count++;
    s.last = date;
    g_stats[0] = s;
}

// ---------- idle ----------
int idle_frames(void) {
    switch (g_idle) {
        case IDLE_30S:  return 30 * 60;
        case IDLE_1MIN: return 60 * 60;
        case IDLE_5MIN: return 5 * 60 * 60;
        default:        return 0;
    }
}

const char *idle_name(int option) {
    switch (option) {
        case IDLE_30S:  return L("30 seconds", "30 detik");
        case IDLE_1MIN: return L("1 minute", "1 menit");
        case IDLE_5MIN: return L("5 minutes", "5 menit");
        default:        return L("Off", "Mati");
    }
}

// ---------- clock ----------
int clock_plausible(int today, int last_seen) {
    return today >= CLOCK_MIN_DATE && today >= last_seen;
}

int clock_remember(int today) {
    if (!clock_plausible(today, g_last_seen) || today <= g_last_seen) return 0;
    g_last_seen = today;
    return 1;
}

int cfg_rename_path(const char *from, const char *to) {
    int n = 0;
    for (int i = 0; i < g_recent_count; i++)
        if (!strcmp(g_recent[i], from)) { snprintf(g_recent[i], CFG_PATH_LEN, "%s", to); n++; }
    for (int i = 0; i < g_fav_count; i++)
        if (!strcmp(g_fav[i], from)) { snprintf(g_fav[i], CFG_PATH_LEN, "%s", to); n++; }
    for (int i = 0; i < g_stats_count; i++)
        if (!strcmp(g_stats[i].path, from)) { snprintf(g_stats[i].path, CFG_PATH_LEN, "%s", to); n++; }
    return n;
}
