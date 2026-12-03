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

#endif
