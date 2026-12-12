// ARK's SETTINGS.TXT: game CPU speed ("cpuclock") and launcher mode
// ("launcher"), e.g.
//   always, cpuclock:333, on
//   always, launcher, off
// It uses the same "runlevel, name, on/off" format as PLUGINS.TXT, so the
// tested PLUGINS.TXT editor (plugins_core) is reused. Only the line being
// changed is rewritten; everything else is kept. Saving is crash-safe and
// keeps the previous copy as SETTINGS.BAK.
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "plugins_core.h"
#include "fsutil.h"
#include "ui.h"

static const char *candidates[] = {
    "ef0:/PSP/SAVEDATA/ARK_01234/SETTINGS.TXT",
    "ms0:/PSP/SAVEDATA/ARK_01234/SETTINGS.TXT",
};

static PluginFile file;
static const char *path;
static char buf[PC_MAX_LINES * PC_LINE_LEN];
static PluginEntry entries[PC_MAX_LINES];

static int load(void) {
    for (unsigned i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++) {
        int n = fs_read(candidates[i], buf, sizeof(buf));
        if (n < 0) continue;
        if (pc_load(&file, buf, n) < 0) return -2;      // too long: do not touch
        path = candidates[i];
        return 0;
    }
    return -1;
}

// Index of the entry whose name starts with `prefix` (and is exactly it when
// `exact`), or -1. With `id` NULL only global lines count, not a game's own
// line such as "ULUS10512, cpuclock:333, on"; otherwise only that game's lines.
static int find_for(const char *prefix, int exact, const char *id) {
    int count = pc_parse(&file, entries, PC_MAX_LINES);
    size_t n = strlen(prefix);
    for (int i = 0; i < count; i++) {
        if (id ? strcmp(entries[i].runlevel, id) != 0 : pc_is_game_id(entries[i].runlevel)) continue;
        if (!strncmp(entries[i].path, prefix, n) && (!exact || entries[i].path[n] == '\0'))
            return i;
    }
    return -1;
}

static int find(const char *prefix, int exact) { return find_for(prefix, exact, NULL); }

static int save(void) {
    int len = pc_serialize(&file, buf, sizeof(buf));
    if (len < 0) return -4;
    return fs_write_safe(path, buf, len);
}

// Sets entry `name` on/off, adding "always, <name>, on" if it is missing.
static int set_entry(const char *prefix, int exact, const char *name, int on) {
    int i = find(prefix, exact);
    if (i >= 0) {
        snprintf(entries[i].path, sizeof(entries[i].path), "%s", name);
        entries[i].enabled = on;
        pc_apply(&file, &entries[i]);
    } else {
        if (!on) return 0;                               // nothing to turn off
        if (file.line_count >= PC_MAX_LINES) return -3;
        snprintf(file.lines[file.line_count++], PC_LINE_LEN, "always, %s, on", name);
    }
    return save();
}

const char *arkset_path(void) {
    return load() == 0 ? path : NULL;
}

int arkset_get_clock(void) {
    if (load() < 0) return -1;
    int i = find("cpuclock", 0);
    if (i < 0 || !entries[i].enabled) return 0;
    const char *colon = strchr(entries[i].path, ':');
    return colon ? atoi(colon + 1) : 0;
}

int arkset_set_clock(int mhz) {
    if (load() < 0) return -1;
    if (mhz <= 0) {                                      // off: keep the old value in the line
        int i = find("cpuclock", 0);
        if (i < 0) return 0;
        entries[i].enabled = 0;
        pc_apply(&file, &entries[i]);
        return save();
    }
    char name[24];
    snprintf(name, sizeof(name), "cpuclock:%d", mhz);
    return set_entry("cpuclock", 0, name, 1);
}

int arkset_get_launcher(void) {
    if (load() < 0) return -1;
    int i = find("launcher", 1);
    return i >= 0 && entries[i].enabled;
}

int arkset_set_launcher(int on) {
    if (load() < 0) return -1;
    return set_entry("launcher", 1, "launcher", on);
}

// ---------- per game (the disc ID as runlevel) ----------
// "ULUS10512, cpuclock:333, on" sets the CPU speed for that game only. ARK
// reads SETTINGS.TXT when a game starts, so it works from the XMB too.

int arkset_get_game_clock(const char *id) {
    if (!pc_is_game_id(id) || load() < 0) return -1;
    int i = find_for("cpuclock", 0, id);
    if (i < 0 || !entries[i].enabled) return 0;
    const char *colon = strchr(entries[i].path, ':');
    return colon ? atoi(colon + 1) : 0;
}

// mhz 0 = this game uses the global setting again (its line is turned off).
int arkset_set_game_clock(const char *id, int mhz) {
    if (!pc_is_game_id(id)) return -2;
    if (load() < 0) return -1;
    int i = find_for("cpuclock", 0, id);
    if (mhz <= 0) {
        if (i < 0) return 0;
        entries[i].enabled = 0;
        pc_apply(&file, &entries[i]);
        return save();
    }
    char name[24];
    snprintf(name, sizeof(name), "cpuclock:%d", mhz);
    if (i >= 0) {
        snprintf(entries[i].path, sizeof(entries[i].path), "%s", name);
        entries[i].enabled = 1;
        pc_apply(&file, &entries[i]);
    } else {
        if (file.line_count >= PC_MAX_LINES) return -3;
        snprintf(file.lines[file.line_count++], PC_LINE_LEN, "%s, %s, on", id, name);
    }
    return save();
}
