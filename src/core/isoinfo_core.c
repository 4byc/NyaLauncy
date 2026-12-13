#include "isoinfo_core.h"
#include <string.h>
#include <stdio.h>

#define SECTOR 2048
#define DIR_BUF (SECTOR * 8)        // directories bigger than this are not searched past
#define SFO_BUF (SECTOR * 4)

static unsigned int le32(const unsigned char *p) {
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned int)p[3] << 24);
}
static unsigned int le16(const unsigned char *p) { return p[0] | (p[1] << 8); }

// Finds `name` in the directory at (lba, size). ISO names may end in ";1".
static int find_entry(iso_read_fn rd, void *ctx, unsigned int lba, unsigned int size,
                      const char *name, int want_dir, unsigned int *out_lba, unsigned int *out_size) {
    static unsigned char buf[DIR_BUF];
    if (size > DIR_BUF) size = DIR_BUF;
    if (rd(ctx, lba * SECTOR, buf, size) != (int)size) return -1;

    size_t nlen = strlen(name);
    unsigned int pos = 0;
    while (pos < size) {
        unsigned int rec = buf[pos];
        if (rec == 0) {                       // padding up to the next sector
            pos = (pos / SECTOR + 1) * SECTOR;
            continue;
        }
        if (pos + rec > size || rec < 34) break;
        unsigned int name_len = buf[pos + 32];
        const char *ename = (const char *)&buf[pos + 33];
        int is_dir = (buf[pos + 25] & 2) != 0;
        if (is_dir == want_dir && name_len >= nlen && !strncmp(ename, name, nlen) &&
            (name_len == nlen || ename[nlen] == ';')) {
            *out_lba = le32(&buf[pos + 2]);
            *out_size = le32(&buf[pos + 10]);
            return 0;
        }
        pos += rec;
    }
    return -1;
}

int sfo_get_string(const unsigned char *sfo, int size, const char *key, char *out, int cap) {
    if (size < 20 || memcmp(sfo, "\0PSF", 4) != 0) return -1;
    unsigned int key_tab = le32(sfo + 8), data_tab = le32(sfo + 12), count = le32(sfo + 16);
    for (unsigned int i = 0; i < count; i++) {
        unsigned int e = 20 + i * 16;
        if (e + 16 > (unsigned int)size) return -1;
        unsigned int koff = key_tab + le16(sfo + e);
        unsigned int fmt  = le16(sfo + e + 2);
        unsigned int len  = le32(sfo + e + 4);
        unsigned int doff = data_tab + le32(sfo + e + 12);
        if (koff >= (unsigned int)size) return -1;
        if (strncmp((const char *)sfo + koff, key, size - koff) != 0) continue;
        if (fmt != 0x0204 || doff + len > (unsigned int)size) return -1;   // utf-8 string
        int n = (int)len;
        while (n > 0 && sfo[doff + n - 1] == '\0') n--;
        if (n >= cap) n = cap - 1;
        memcpy(out, sfo + doff, n);
        out[n] = '\0';
        return 0;
    }
    return -1;
}

// PBP header: "\0PBP", version, then u32 offsets: PARAM.SFO at 0x08 and
// ICON0 (which follows PARAM.SFO) at 0x0C.
int pbp_get_info(iso_read_fn rd, void *ctx, char *title, int title_cap, char *category, int cat_cap) {
    unsigned char hdr[16];
    if (rd(ctx, 0, hdr, sizeof(hdr)) != (int)sizeof(hdr)) return -1;
    if (memcmp(hdr, "\0PBP", 4) != 0) return -2;

    unsigned int off = le32(hdr + 8), end = le32(hdr + 12);
    if (end <= off) return -3;
    unsigned int size = end - off;
    static unsigned char sfo[SFO_BUF];
    if (size > SFO_BUF) size = SFO_BUF;
    if (rd(ctx, off, sfo, size) != (int)size) return -4;

    int found = 0;
    if (title && sfo_get_string(sfo, size, "TITLE", title, title_cap) == 0) found = 1;
    if (category) {
        if (sfo_get_string(sfo, size, "CATEGORY", category, cat_cap) == 0) found = 1;
        else category[0] = '\0';
    }
    return found ? 0 : -5;
}

int pbp_get_string(iso_read_fn rd, void *ctx, const char *key, char *out, int cap) {
    unsigned char hdr[16];
    if (rd(ctx, 0, hdr, sizeof(hdr)) != (int)sizeof(hdr)) return -1;
    if (memcmp(hdr, "\0PBP", 4) != 0) return -2;
    unsigned int off = le32(hdr + 8), end = le32(hdr + 12);
    if (end <= off) return -3;
    unsigned int size = end - off;
    static unsigned char sfo[SFO_BUF];
    if (size > SFO_BUF) size = SFO_BUF;
    if (rd(ctx, off, sfo, size) != (int)size) return -4;
    return sfo_get_string(sfo, size, key, out, cap) == 0 ? 0 : -5;
}

// Reads PSP_GAME/PARAM.SFO of a plain ISO into a static buffer.
// Returns its size, or <0 if it is not a plain ISO or has no PARAM.SFO.
static int iso_read_sfo(iso_read_fn rd, void *ctx, unsigned char **out) {
    unsigned char pvd[SECTOR];
    if (rd(ctx, 16 * SECTOR, pvd, SECTOR) != SECTOR) return -1;
    if (pvd[0] != 1 || memcmp(pvd + 1, "CD001", 5) != 0) return -2;    // not ISO 9660

    unsigned int root_lba = le32(pvd + 156 + 2), root_size = le32(pvd + 156 + 10);
    unsigned int dir_lba, dir_size, sfo_lba, sfo_size;
    if (find_entry(rd, ctx, root_lba, root_size, "PSP_GAME", 1, &dir_lba, &dir_size) < 0) return -3;
    if (find_entry(rd, ctx, dir_lba, dir_size, "PARAM.SFO", 0, &sfo_lba, &sfo_size) < 0) return -4;

    static unsigned char sfo[SFO_BUF];
    if (sfo_size > SFO_BUF) sfo_size = SFO_BUF;
    if (rd(ctx, sfo_lba * SECTOR, sfo, sfo_size) != (int)sfo_size) return -5;
    *out = sfo;
    return (int)sfo_size;
}

int iso_get_string(iso_read_fn rd, void *ctx, const char *key, char *out, int cap) {
    unsigned char *sfo;
    int size = iso_read_sfo(rd, ctx, &sfo);
    if (size < 0) return size;
    return sfo_get_string(sfo, size, key, out, cap) == 0 ? 0 : -6;
}

int iso_get_info(iso_read_fn rd, void *ctx, char *title, int title_cap, char *id, int id_cap) {
    unsigned char *sfo;
    int r = iso_read_sfo(rd, ctx, &sfo);
    if (r < 0) return r;
    unsigned int sfo_size = (unsigned int)r;
    int ok = 0;
    if (title && sfo_get_string(sfo, sfo_size, "TITLE", title, title_cap) == 0) ok = 1;
    if (id) { if (sfo_get_string(sfo, sfo_size, "DISC_ID", id, id_cap) < 0) id[0] = '\0'; }
    return ok ? 0 : -6;
}

int iso_find_in(iso_read_fn rd, void *ctx, const char *dir, const char *name, unsigned int *off, unsigned int *size) {
    unsigned char pvd[SECTOR];
    if (rd(ctx, 16 * SECTOR, pvd, SECTOR) != SECTOR) return -1;
    if (pvd[0] != 1 || memcmp(pvd + 1, "CD001", 5) != 0) return -2;
    unsigned int root_lba = le32(pvd + 156 + 2), root_size = le32(pvd + 156 + 10);
    unsigned int dir_lba, dir_size, lba;
    if (find_entry(rd, ctx, root_lba, root_size, dir, 1, &dir_lba, &dir_size) < 0) return -3;
    if (find_entry(rd, ctx, dir_lba, dir_size, name, 0, &lba, size) < 0) return -4;
    *off = lba * SECTOR;
    return 0;
}

int iso_find_file(iso_read_fn rd, void *ctx, const char *name, unsigned int *off, unsigned int *size) {
    return iso_find_in(rd, ctx, "PSP_GAME", name, off, size);
}

int iso_video_info(iso_read_fn rd, void *ctx, char *title, int title_cap) {
    unsigned int off, size;
    if (iso_find_in(rd, ctx, "UMD_VIDEO", "PLAYLIST.UMD", &off, &size) < 0) return 0;
    if (title && title_cap > 0 && iso_find_in(rd, ctx, "UMD_VIDEO", "PARAM.SFO", &off, &size) == 0) {
        static unsigned char sfo[SFO_BUF];
        if (size > SFO_BUF) size = SFO_BUF;
        if (rd(ctx, off, sfo, size) == (int)size && sfo_get_string(sfo, size, "TITLE", title, title_cap) < 0)
            title[0] = '\0';
    }
    return 1;
}

int pbp_find_entry(iso_read_fn rd, void *ctx, int entry, unsigned int *off, unsigned int *size) {
    unsigned char hdr[40];
    if (entry < 0 || entry > 6) return -4;
    if (rd(ctx, 0, hdr, sizeof(hdr)) != (int)sizeof(hdr)) return -1;
    if (memcmp(hdr, "\0PBP", 4) != 0) return -2;
    unsigned int a = le32(hdr + 8 + entry * 4), b = le32(hdr + 12 + entry * 4);
    if (b <= a) return -3;                       // entry is empty
    *off = a;
    *size = b - a;
    return 0;
}
