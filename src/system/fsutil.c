#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <string.h>
#include <stdio.h>
#include "fsutil.h"

int fs_exists(const char *path) {
    SceIoStat st;
    return sceIoGetstat(path, &st) >= 0;
}

int fs_read(const char *path, void *buf, int cap) {
    SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0);
    if (fd < 0) return -1;
    int n = sceIoRead(fd, buf, cap);
    sceIoClose(fd);
    if (n < 0) return -1;
    return n >= cap ? -2 : n;
}

void fs_with_ext(const char *path, const char *ext, char *out, int cap) {
    snprintf(out, cap, "%s", path);
    char *dot = strrchr(out, '.');
    char *slash = strrchr(out, '/');
    if (!dot || (slash && dot < slash)) dot = out + strlen(out);
    snprintf(dot, cap - (dot - out), "%s", ext);
}

int fs_read_or_backup(const char *path, void *buf, int cap) {
    int n = fs_read(path, buf, cap);
    if (n > 0 || n == -2) return n;
    char bak[256];
    fs_with_ext(path, ".BAK", bak, sizeof(bak));
    return fs_read(bak, buf, cap);
}

static int write_plain(const char *path, const void *data, int len) {
    SceUID fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
    if (fd < 0) return fd;
    int n = sceIoWrite(fd, data, len);
    sceIoClose(fd);
    return n == len ? 0 : -1;
}

// Flushes the storage that holds path, so a write survives a restart or
// shutdown that follows soon after (ef0 keeps writes in a cache).
static void sync_dev(const char *path) {
    char dev[8];
    const char *colon = strchr(path, ':');
    if (!colon || colon - path > 5) return;
    snprintf(dev, sizeof(dev), "%.*s", (int)(colon - path + 1), path);
    sceIoSync(dev, 0);
}

static int write_safe(const char *path, const void *data, int len);

int fs_write_safe(const char *path, const void *data, int len) {
    int r = write_safe(path, data, len);
    sync_dev(path);
    return r;
}

static int write_safe(const char *path, const void *data, int len) {
    char tmp[256], bak[256];
    fs_with_ext(path, ".TMP", tmp, sizeof(tmp));
    fs_with_ext(path, ".BAK", bak, sizeof(bak));

    // 1. Complete new copy next to the old file
    if (write_plain(tmp, data, len) < 0) {
        sceIoRemove(tmp);
        return -1;
    }

    // 2. Old file becomes the backup
    int had_old = fs_exists(path);
    if (had_old) {
        sceIoRemove(bak);
        if (sceIoRename(path, bak) < 0) {
            // Rename not possible here: fall back to a plain overwrite. The
            // complete .TMP copy stays until the overwrite has succeeded.
            int r = write_plain(path, data, len);
            if (r == 0) sceIoRemove(tmp);
            return r;
        }
    }

    // 3. New copy takes the file's name
    if (sceIoRename(tmp, path) < 0) {
        if (had_old) sceIoRename(bak, path);     // put the old file back
        int r = write_plain(path, data, len);
        if (r == 0) sceIoRemove(tmp);
        return r;
    }
    return 0;
}

#define CHUNK 16384
static char chunk_a[CHUNK], chunk_b[CHUNK];

int fs_copy(const char *src, const char *dst) {
    char tmp[256];
    fs_with_ext(dst, ".TMP", tmp, sizeof(tmp));
    SceUID in = sceIoOpen(src, PSP_O_RDONLY, 0);
    if (in < 0) return -1;
    SceUID out = sceIoOpen(tmp, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
    if (out < 0) { sceIoClose(in); return -2; }
    int ok = 1, n;
    while ((n = sceIoRead(in, chunk_a, CHUNK)) > 0)
        if (sceIoWrite(out, chunk_a, n) != n) { ok = 0; break; }
    if (n < 0) ok = 0;
    sceIoClose(in);
    sceIoClose(out);
    if (!ok) { sceIoRemove(tmp); return -3; }
    sceIoRemove(dst);
    if (sceIoRename(tmp, dst) < 0) { sceIoRemove(tmp); return -4; }
    return 0;
}

int fs_same(const char *a, const char *b) {
    SceUID fa = sceIoOpen(a, PSP_O_RDONLY, 0);
    if (fa < 0) return 0;
    SceUID fb = sceIoOpen(b, PSP_O_RDONLY, 0);
    if (fb < 0) { sceIoClose(fa); return 0; }
    int same = 1;
    while (same) {
        int na = sceIoRead(fa, chunk_a, CHUNK), nb = sceIoRead(fb, chunk_b, CHUNK);
        if (na != nb || na < 0) same = 0;
        else if (na == 0) break;
        else if (memcmp(chunk_a, chunk_b, na)) same = 0;
    }
    sceIoClose(fa);
    sceIoClose(fb);
    return same;
}

// ---------- folders ----------
#define MAX_DEPTH 16

int fs_is_dir(const char *path) {
    SceIoStat st;
    if (sceIoGetstat(path, &st) < 0) return 0;
    return FIO_S_ISDIR(st.st_mode);
}

static int is_dot(const char *n) {
    return n[0] == '.' && (n[1] == '\0' || (n[1] == '.' && n[2] == '\0'));
}

static long long tree_size(const char *path, int depth) {
    SceIoStat st;
    if (sceIoGetstat(path, &st) < 0) return 0;
    if (!FIO_S_ISDIR(st.st_mode)) return st.st_size;
    if (depth > MAX_DEPTH) return 0;
    long long total = 0;
    SceUID d = sceIoDopen(path);
    if (d < 0) return 0;
    SceIoDirent ent;
    memset(&ent, 0, sizeof(ent));
    while (sceIoDread(d, &ent) > 0) {
        if (!is_dot(ent.d_name)) {
            char sub[256];
            snprintf(sub, sizeof(sub), "%s/%s", path, ent.d_name);
            total += FIO_S_ISDIR(ent.d_stat.st_mode) ? tree_size(sub, depth + 1) : ent.d_stat.st_size;
        }
        memset(&ent, 0, sizeof(ent));
    }
    sceIoDclose(d);
    return total;
}

long long fs_tree_size(const char *path) { return tree_size(path, 0); }

static int copy_tree(const char *src, const char *dst, fs_progress_fn cb, int depth) {
    if (cb) cb(src);
    if (!fs_is_dir(src)) return fs_copy(src, dst);
    if (depth > MAX_DEPTH) return -10;
    if (sceIoMkdir(dst, 0777) < 0 && !fs_is_dir(dst)) return -11;
    SceUID d = sceIoDopen(src);
    if (d < 0) return -12;
    int r = 0;
    SceIoDirent ent;
    memset(&ent, 0, sizeof(ent));
    while (r == 0 && sceIoDread(d, &ent) > 0) {
        if (!is_dot(ent.d_name)) {
            char s[256], t[256];
            snprintf(s, sizeof(s), "%s/%s", src, ent.d_name);
            snprintf(t, sizeof(t), "%s/%s", dst, ent.d_name);
            r = copy_tree(s, t, cb, depth + 1);
        }
        memset(&ent, 0, sizeof(ent));
    }
    sceIoDclose(d);
    return r;
}

// True if `path` is `dir` itself or somewhere inside it.
static int inside(const char *path, const char *dir) {
    size_t n = strlen(dir);
    return !strncasecmp(path, dir, n) && (path[n] == '\0' || path[n] == '/');
}

int fs_copy_tree(const char *src, const char *dst, fs_progress_fn cb) {
    if (fs_exists(dst)) return -1;          // never overwrite
    if (inside(dst, src)) return -2;        // never copy a folder into itself
    return copy_tree(src, dst, cb, 0);
}

static int delete_tree(const char *path, fs_progress_fn cb, int depth) {
    if (cb) cb(path);
    if (!fs_is_dir(path)) return sceIoRemove(path) < 0 ? -1 : 0;
    if (depth > MAX_DEPTH) return -10;
    // Collect names first: deleting while reading a folder can skip entries.
    for (;;) {
        SceUID d = sceIoDopen(path);
        if (d < 0) return -12;
        char child[256] = "";
        SceIoDirent ent;
        memset(&ent, 0, sizeof(ent));
        while (sceIoDread(d, &ent) > 0) {
            if (!is_dot(ent.d_name)) { snprintf(child, sizeof(child), "%s/%s", path, ent.d_name); break; }
            memset(&ent, 0, sizeof(ent));
        }
        sceIoDclose(d);
        if (!child[0]) break;               // empty: done
        int r = delete_tree(child, cb, depth + 1);
        if (r < 0) return r;
    }
    return sceIoRmdir(path) < 0 ? -13 : 0;
}

int fs_delete_tree(const char *path, fs_progress_fn cb) {
    return delete_tree(path, cb, 0);
}

int fs_move_tree(const char *src, const char *dst, fs_progress_fn cb) {
    if (fs_exists(dst)) return -1;
    if (inside(dst, src)) return -2;
    if (!strncmp(src, dst, 4) && sceIoRename(src, dst) >= 0) return 0;   // same storage
    int r = copy_tree(src, dst, cb, 0);
    if (r < 0) { fs_delete_tree(dst, NULL); return r; }   // leave the source untouched
    return fs_delete_tree(src, cb);
}

void text_ascii(char *s) {
    char *w = s;
    for (char *r = s; *r; r++)
        if ((unsigned char)*r >= 0x20 && (unsigned char)*r < 0x7F) *w++ = *r;
    *w = '\0';
    while (w > s && w[-1] == ' ') *--w = '\0';
}
