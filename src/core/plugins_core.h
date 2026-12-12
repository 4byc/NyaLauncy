// PLUGINS.TXT (ARK format) parser and editor with no PSP dependencies,
// so it can be unit-tested on a PC.
//
// ARK line format:   <runlevel>, <path to .prx>, <on|off>
//   example:         game, ms0:/SEPLUGINS/cwcheat.prx, on
// Blank lines and lines starting with '#' are kept as-is.
#ifndef PLUGINS_CORE_H
#define PLUGINS_CORE_H

#define PC_MAX_LINES 96
#define PC_LINE_LEN  256

typedef struct {
    char lines[PC_MAX_LINES][PC_LINE_LEN];
    int  line_count;
    int  crlf;              // 1 if the original file used \r\n
} PluginFile;

typedef struct {
    int  line;              // line index in PluginFile
    char runlevel[32];      // game / vsh / pops / always / game ID / ...
    char path[200];
    int  enabled;
} PluginEntry;

// Split the file content (buf, len bytes) into lines. Returns 0 on success,
// -1 if the file is too long to handle safely.
int pc_load(PluginFile *f, const char *buf, int len);

// Find plugin entries in the file. Returns the number of entries found.
int pc_parse(const PluginFile *f, PluginEntry *out, int max);

// Rewrite the entry's line to match e->enabled.
void pc_apply(PluginFile *f, const PluginEntry *e);

// Join the lines back into text. Returns the text length, or -1 if the
// buffer is too small.
int pc_serialize(const PluginFile *f, char *out, int cap);

// 1 if `s` is a disc ID used as a runlevel, e.g. ULUS10512 (4 capitals, 5 digits).
int pc_is_game_id(const char *s);

// ---- per-game plugins (a disc ID as the runlevel) ----

// Index of the entry with this runlevel (any case) and path, or -1.
int pc_find(const PluginEntry *e, int n, const char *runlevel, const char *path);

// 1 if `path` is already on for every game (runlevel game, umd or always).
int pc_on_for_all_games(const PluginEntry *e, int n, const char *path);

// Plugins that can run in a game: each path listed with runlevel game, umd,
// always or a disc ID, once, in file order. Returns the count; out[] points
// into e[].path.
int pc_game_plugins(const PluginEntry *e, int n, const char **out, int max);

// Turns `path` on or off for `runlevel`: its line is rewritten, or
// "<runlevel>, <path>, on" is added. Turning off a missing line does nothing.
// Returns 0, or -1 if the file is full.
int pc_set(PluginFile *f, const char *runlevel, const char *path, int on);

#endif
