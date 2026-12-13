// ID3v2 tags of MP3s: title, artist and album. No PSP dependencies.
#include <string.h>
#include "id3_core.h"

static unsigned int be32(const unsigned char *p, int syncsafe) {
    if (syncsafe) return (p[0] & 0x7F) << 21 | (p[1] & 0x7F) << 14 | (p[2] & 0x7F) << 7 | (p[3] & 0x7F);
    return (unsigned int)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
}

// Text frame -> plain text. UTF-16 and UTF-8 keep ASCII and turn anything
// else into '?', which the debug font could not show anyway.
static void copy_text(const unsigned char *p, unsigned int len, char *out, int cap) {
    int o = 0;
    if (cap <= 0) return;
    if (len == 0) { out[0] = '\0'; return; }
    int enc = p[0];
    p++; len--;
    if (enc == 1 || enc == 2) {                         // UTF-16 (with or without BOM)
        int le = enc == 1 && len >= 2 && p[0] == 0xFF && p[1] == 0xFE;
        if (enc == 1 && len >= 2 && ((p[0] == 0xFF && p[1] == 0xFE) || (p[0] == 0xFE && p[1] == 0xFF))) { p += 2; len -= 2; }
        for (unsigned int i = 0; i + 1 < len && o < cap - 1; i += 2) {
            unsigned int c = le ? (p[i] | p[i + 1] << 8) : (p[i] << 8 | p[i + 1]);
            if (c == 0) break;
            out[o++] = c < 0x80 ? (char)c : '?';
        }
    } else {                                            // Latin-1 or UTF-8
        for (unsigned int i = 0; i < len && o < cap - 1; i++) {
            unsigned char c = p[i];
            if (c == 0) break;
            if (c < 0x80) out[o++] = (char)c;
            else if (enc == 3 && (c & 0xC0) == 0x80) continue;    // UTF-8 continuation byte
            else out[o++] = '?';
        }
    }
    while (o > 0 && out[o - 1] == ' ') o--;
    out[o] = '\0';
}

int id3_size(const unsigned char *buf, unsigned int len) {
    if (len < 10 || memcmp(buf, "ID3", 3)) return 0;
    return 10 + (int)be32(buf + 6, 1) + (buf[5] & 0x10 ? 10 : 0);     // + footer
}

int id3_parse(const unsigned char *buf, unsigned int len, Id3Info *info) {
    memset(info, 0, sizeof(*info));
    if (len < 10 || memcmp(buf, "ID3", 3)) return -1;
    int ver = buf[3];
    if (ver < 3 || ver > 4) return -1;                  // v2.2 uses 3-letter frames: skip it
    unsigned int end = 10 + be32(buf + 6, 1);
    if (end > len) end = len;
    unsigned int pos = 10;
    if (buf[5] & 0x40 && pos + 4 <= end)                // extended header
        pos += ver == 4 ? be32(buf + pos, 1) : be32(buf + pos, 0) + 4;
    int found = 0;
    while (pos + 10 <= end && buf[pos]) {
        unsigned int size = be32(buf + pos + 4, ver == 4);
        const unsigned char *data = buf + pos + 10;
        if (pos + 10 + size > end) break;
        if (!memcmp(buf + pos, "TIT2", 4))      { copy_text(data, size, info->title, sizeof(info->title)); found++; }
        else if (!memcmp(buf + pos, "TPE1", 4)) { copy_text(data, size, info->artist, sizeof(info->artist)); found++; }
        else if (!memcmp(buf + pos, "TALB", 4)) { copy_text(data, size, info->album, sizeof(info->album)); found++; }
        pos += 10 + size;
    }
    return found;
}

int id3_picture(const unsigned char *buf, unsigned int len, unsigned int *off, unsigned int *size) {
    if (len < 10 || memcmp(buf, "ID3", 3)) return -1;
    int ver = buf[3];
    if (ver < 3 || ver > 4) return -1;
    unsigned int end = 10 + be32(buf + 6, 1);
    if (end > len) end = len;
    unsigned int pos = 10;
    if (buf[5] & 0x40 && pos + 4 <= end)
        pos += ver == 4 ? be32(buf + pos, 1) : be32(buf + pos, 0) + 4;
    while (pos + 10 <= end && buf[pos]) {
        unsigned int fsize = be32(buf + pos + 4, ver == 4);
        if (pos + 10 + fsize > end) break;
        if (!memcmp(buf + pos, "APIC", 4) && fsize > 4) {
            const unsigned char *d = buf + pos + 10, *e = d + fsize;
            int enc = *d++;
            while (d < e && *d) d++;                    // MIME type
            d += 2;                                     // its end, picture type
            if (enc == 1 || enc == 2) {                 // UTF-16 description
                while (d + 1 < e && (d[0] || d[1])) d += 2;
                d += 2;
            } else {
                while (d < e && *d) d++;
                d++;
            }
            if (d < e) { *off = (unsigned int)(d - buf); *size = (unsigned int)(e - d); return 0; }
        }
        pos += 10 + fsize;
    }
    return -1;
}
