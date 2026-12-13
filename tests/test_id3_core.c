// ID3v2 reader tests on a PC: bash tests/run.sh
#include <stdio.h>
#include <string.h>
#include "id3_core.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

static unsigned char buf[512];
static unsigned int len;

static void start(int ver) { memcpy(buf, "ID3", 3); buf[3] = ver; buf[4] = 0; buf[5] = 0; len = 10; }
static void frame(const char *id, int ver, const unsigned char *data, unsigned int n) {
    memcpy(buf + len, id, 4);
    unsigned int s = n;
    if (ver == 4) { buf[len+4] = s >> 21 & 0x7F; buf[len+5] = s >> 14 & 0x7F; buf[len+6] = s >> 7 & 0x7F; buf[len+7] = s & 0x7F; }
    else { buf[len+4] = s >> 24; buf[len+5] = s >> 16; buf[len+6] = s >> 8; buf[len+7] = s; }
    buf[len+8] = buf[len+9] = 0;
    memcpy(buf + len + 10, data, n);
    len += 10 + n;
}
static void finish(void) {
    unsigned int s = len - 10;
    buf[6] = s >> 21 & 0x7F; buf[7] = s >> 14 & 0x7F; buf[8] = s >> 7 & 0x7F; buf[9] = s & 0x7F;
}

int main(void) {
    Id3Info info;

    // v2.3, Latin-1
    start(3);
    frame("TIT2", 3, (const unsigned char *)"\0Blossom", 8);
    frame("TPE1", 3, (const unsigned char *)"\0Porter Robinson", 16);
    frame("APIC", 3, (const unsigned char *)"\0image/jpeg\0\3\0xxxx", 19);
    frame("TALB", 3, (const unsigned char *)"\0Nurture", 8);
    finish();
    CHECK(id3_parse(buf, len, &info) == 3);
    CHECK(!strcmp(info.title, "Blossom") && !strcmp(info.artist, "Porter Robinson") && !strcmp(info.album, "Nurture"));
    CHECK(id3_size(buf, len) == (int)len);

    // v2.4, UTF-8 with a non-ASCII letter
    start(4);
    frame("TIT2", 4, (const unsigned char *)"\3Caf\xC3\xA9", 6);
    finish();
    CHECK(id3_parse(buf, len, &info) == 1 && !strcmp(info.title, "Caf?"));

    // UTF-16 with BOM (little endian)
    start(3);
    frame("TPE1", 3, (const unsigned char *)"\1\xFF\xFEN\0y\0a\0", 9);
    finish();
    CHECK(id3_parse(buf, len, &info) == 1 && !strcmp(info.artist, "Nya"));

    // No tag, a cut-off tag, and a frame claiming to be too long
    CHECK(id3_parse((const unsigned char *)"\xFF\xFB\xE0\x64", 4, &info) == -1);
    CHECK(id3_size((const unsigned char *)"\xFF\xFB\xE0\x64", 4) == 0);
    start(3);
    frame("TIT2", 3, (const unsigned char *)"\0Long", 5);
    finish();
    buf[14] = 0x7F;                                     // size far past the end
    CHECK(id3_parse(buf, len, &info) == 0 && info.title[0] == '\0');
    start(3); frame("TIT2", 3, (const unsigned char *)"\0Cut", 4); finish();
    CHECK(id3_parse(buf, 15, &info) == 0);              // only part of the tag was read

    // cover picture
    {
        unsigned int off = 0, sz = 0;
        start(3);
        frame("TIT2", 3, (const unsigned char *)"\0Art", 4);
        frame("APIC", 3, (const unsigned char *)"\0image/jpeg\0\3cover\0JPEGDATA", 27);
        finish();
        CHECK(id3_picture(buf, len, &off, &sz) == 0 && sz == 8 && !memcmp(buf + off, "JPEGDATA", 8));
        start(3); frame("TIT2", 3, (const unsigned char *)"\0Art", 4); finish();
        CHECK(id3_picture(buf, len, &off, &sz) == -1);
    }

    printf(fails ? "%d test(s) FAILED\n" : "All tests passed\n", fails);
    return fails != 0;
}
