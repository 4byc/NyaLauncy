#include "plugins_core.h"
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <strings.h>

int pc_load(PluginFile *f, const char *buf, int len) {
    memset(f, 0, sizeof(*f));
    int start = 0;
    for (int i = 0; i <= len; i++) {
        if (i == len || buf[i] == '\n') {
            int end = i;
            if (end > start && buf[end - 1] == '\r') { end--; f->crlf = 1; }
            if (i == len && end == start) break;          // no extra empty line at the end
            if (f->line_count >= PC_MAX_LINES) return -1;
            if (end - start >= PC_LINE_LEN) return -1;
            memcpy(f->lines[f->line_count], buf + start, end - start);
            f->lines[f->line_count][end - start] = '\0';
            f->line_count++;
            start = i + 1;
        }
    }
    return 0;
}

// Copy the trimmed field [s, e) into out.
static void copy_trim(const char *s, const char *e, char *out, int cap) {
    while (s < e && isspace((unsigned char)*s)) s++;
    while (e > s && isspace((unsigned char)e[-1])) e--;
    int n = (int)(e - s);
    if (n >= cap) n = cap - 1;
    memcpy(out, s, n);
    out[n] = '\0';
}

static int parse_state(const char *s, int *enabled) {
    char v[16];
    int i = 0;
    for (; s[i] && i < 15; i++) v[i] = (char)tolower((unsigned char)s[i]);
    v[i] = '\0';
    if (!strcmp(v, "on") || !strcmp(v, "1") || !strcmp(v, "true")
        || !strcmp(v, "enabled") || !strcmp(v, "enable"))   { *enabled = 1; return 0; }
    if (!strcmp(v, "off") || !strcmp(v, "0") || !strcmp(v, "false")
        || !strcmp(v, "disabled") || !strcmp(v, "disable")) { *enabled = 0; return 0; }
    return -1;
}

int pc_parse(const PluginFile *f, PluginEntry *out, int max) {
    int n = 0;
    for (int i = 0; i < f->line_count && n < max; i++) {
        const char *l = f->lines[i];
        const char *p = l;
        while (isspace((unsigned char)*p)) p++;
        if (*p == '\0' || *p == '#') continue;

        const char *c1 = strchr(l, ',');
        if (!c1) continue;
        const char *c2 = strchr(c1 + 1, ',');
        if (!c2 || strchr(c2 + 1, ',')) continue;          // must be exactly 3 fields

        PluginEntry *e = &out[n];
        char state[16];
        copy_trim(l, c1, e->runlevel, sizeof(e->runlevel));
        copy_trim(c1 + 1, c2, e->path, sizeof(e->path));
        copy_trim(c2 + 1, l + strlen(l), state, sizeof(state));
        if (!e->runlevel[0] || !e->path[0]) continue;
        if (parse_state(state, &e->enabled) < 0) continue;
        e->line = i;
        n++;
    }
    return n;
}

void pc_apply(PluginFile *f, const PluginEntry *e) {
    snprintf(f->lines[e->line], PC_LINE_LEN, "%s, %s, %s",
             e->runlevel, e->path, e->enabled ? "on" : "off");
}

int pc_serialize(const PluginFile *f, char *out, int cap) {
    const char *nl = f->crlf ? "\r\n" : "\n";
    int nl_len = (int)strlen(nl);
    int pos = 0;
    for (int i = 0; i < f->line_count; i++) {
        int len = (int)strlen(f->lines[i]);
        if (pos + len + nl_len >= cap) return -1;
        memcpy(out + pos, f->lines[i], len);
        pos += len;
        memcpy(out + pos, nl, nl_len);
        pos += nl_len;
    }
    out[pos] = '\0';
    return pos;
}

int pc_is_game_id(const char *s) {
    if (!s || strlen(s) != 9) return 0;
    for (int i = 0; i < 4; i++) if (s[i] < 'A' || s[i] > 'Z') return 0;
    for (int i = 4; i < 9; i++) if (s[i] < '0' || s[i] > '9') return 0;
    return 1;
}

int pc_find(const PluginEntry *e, int n, const char *runlevel, const char *path) {
    for (int i = 0; i < n; i++)
        if (!strcasecmp(e[i].runlevel, runlevel) && !strcmp(e[i].path, path)) return i;
    return -1;
}

static int game_runlevel(const char *r) {
    return !strcasecmp(r, "game") || !strcasecmp(r, "umd") || !strcasecmp(r, "always");
}

int pc_on_for_all_games(const PluginEntry *e, int n, const char *path) {
    for (int i = 0; i < n; i++)
        if (e[i].enabled && game_runlevel(e[i].runlevel) && !strcmp(e[i].path, path)) return 1;
    return 0;
}

int pc_game_plugins(const PluginEntry *e, int n, const char **out, int max) {
    int count = 0;
    for (int i = 0; i < n && count < max; i++) {
        if (!game_runlevel(e[i].runlevel) && !pc_is_game_id(e[i].runlevel)) continue;
        int seen = 0;
        for (int k = 0; k < count && !seen; k++) seen = !strcmp(out[k], e[i].path);
        if (!seen) out[count++] = e[i].path;
    }
    return count;
}

int pc_set(PluginFile *f, const char *runlevel, const char *path, int on) {
    static PluginEntry tmp[PC_MAX_LINES];
    int n = pc_parse(f, tmp, PC_MAX_LINES);
    int i = pc_find(tmp, n, runlevel, path);
    if (i >= 0) {
        tmp[i].enabled = on;
        pc_apply(f, &tmp[i]);
        return 0;
    }
    if (!on) return 0;
    if (f->line_count >= PC_MAX_LINES) return -1;
    snprintf(f->lines[f->line_count++], PC_LINE_LEN, "%s, %s, on", runlevel, path);
    return 0;
}
