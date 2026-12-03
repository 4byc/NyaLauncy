// Game title cache, see library_core.h.
//
// File format, one game per line after a version line:
//   v=1
//   ef0:/ISO/Persona3.iso|ULUS10512|Persona 3 Portable|1929379840|1234567890
//   (path | disc ID | title | size in bytes | stamp)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "library_core.h"

unsigned int lib_stamp(int year, int month, int day, int hour, int min, int sec) {
    unsigned int y = year >= 1980 ? (unsigned int)(year - 1980) : 0;
    return (y & 0x3f) << 26 | (month & 0xf) << 22 | (day & 0x1f) << 17 |
           (hour & 0x1f) << 12 | (min & 0x3f) << 6 | (sec & 0x3f);
}

static void copy_clean(char *dst, int cap, const char *src) {
    int i = 0;
    for (; src && src[i] && i < cap - 1; i++) {
        char c = src[i];
        dst[i] = (c == '|' || c == '\n' || c == '\r') ? ' ' : c;
    }
    dst[i] = '\0';
}

// Splits `line` at '|' into at most `max` fields. Returns the field count.
static int split(char *line, char **f, int max) {
    int n = 0;
    f[n++] = line;
    for (char *p = line; *p && n < max; p++)
        if (*p == '|') { *p = '\0'; f[n++] = p + 1; }
    return n;
}

int lib_parse(Library *lib, const char *text) {
    lib->count = 0;
    lib->dirty = 0;
    if (!text) return 0;
    int version_ok = 0;
    char line[LIB_PATH_LEN + 128];
    const char *p = text;
    while (*p) {
        const char *end = strchr(p, '\n');
        int len = end ? (int)(end - p) : (int)strlen(p);
        if (len > 0 && p[len - 1] == '\r') len--;
        if (len < (int)sizeof(line)) {
            memcpy(line, p, len);
            line[len] = '\0';
            if (!strcmp(line, "v=1")) version_ok = 1;
            else if (version_ok && lib->count < LIB_MAX) {
                char *f[5];
                if (split(line, f, 5) == 5 && f[0][0] && strlen(f[0]) < LIB_PATH_LEN) {
                    char *e1, *e2;
                    unsigned long long size = strtoull(f[3], &e1, 10);
                    unsigned long stamp = strtoul(f[4], &e2, 10);
                    if (*f[3] && !*e1 && *f[4] && !*e2) {
                        LibEntry *e = &lib->e[lib->count++];
                        copy_clean(e->path, sizeof(e->path), f[0]);
                        copy_clean(e->id, sizeof(e->id), f[1]);
                        copy_clean(e->title, sizeof(e->title), f[2]);
                        e->size = size;
                        e->stamp = (unsigned int)stamp;
                    }
                }
            }
        }
        if (!end) break;
        p = end + 1;
    }
    return lib->count;
}

int lib_format(const Library *lib, char *out, int cap) {
    int len = snprintf(out, cap, "v=1\n");
    if (len < 0 || len >= cap) return -1;
    for (int i = 0; i < lib->count; i++) {
        const LibEntry *e = &lib->e[i];
        int n = snprintf(out + len, cap - len, "%s|%s|%s|%llu|%u\n",
                         e->path, e->id, e->title, e->size, e->stamp);
        if (n < 0 || n >= cap - len) return -1;
        len += n;
    }
    return len;
}

static int find_index(const Library *lib, const char *path) {
    for (int i = 0; i < lib->count; i++)
        if (!strcmp(lib->e[i].path, path)) return i;
    return -1;
}

const LibEntry *lib_find(const Library *lib, const char *path, unsigned long long size, unsigned int stamp) {
    int i = find_index(lib, path);
    if (i < 0 || lib->e[i].size != size || lib->e[i].stamp != stamp) return NULL;
    return &lib->e[i];
}

int lib_put(Library *lib, const char *path, const char *id, const char *title,
            unsigned long long size, unsigned int stamp) {
    if (!path || !path[0] || strlen(path) >= LIB_PATH_LEN) return -1;
    int i = find_index(lib, path);
    if (i < 0) {
        if (lib->count >= LIB_MAX) return -1;
        i = lib->count++;
    }
    LibEntry *e = &lib->e[i];
    copy_clean(e->path, sizeof(e->path), path);
    copy_clean(e->id, sizeof(e->id), id);
    copy_clean(e->title, sizeof(e->title), title);
    e->size = size;
    e->stamp = stamp;
    lib->dirty = 1;
    return 0;
}

void lib_prune(Library *lib, const char *const *keep, int keep_count) {
    int w = 0;
    for (int i = 0; i < lib->count; i++) {
        int found = 0;
        for (int k = 0; k < keep_count && !found; k++)
            if (!strcmp(lib->e[i].path, keep[k])) found = 1;
        if (found) {
            if (w != i) lib->e[w] = lib->e[i];
            w++;
        }
    }
    if (w != lib->count) lib->dirty = 1;
    lib->count = w;
}
