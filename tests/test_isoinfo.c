// ISO title reader tests on a PC:
//   gcc -I.. test_isoinfo.c ../isoinfo_core.c -o test_isoinfo
//   ./test_isoinfo                 (built-in PARAM.SFO tests)
//   ./test_isoinfo game1.iso ...   (also prints the title and ID of real ISOs)
#include <stdio.h>
#include <string.h>
#include "isoinfo_core.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

static int file_read(void *ctx, unsigned int off, void *buf, unsigned int len) {
    FILE *f = ctx;
    if (fseek(f, (long)off, SEEK_SET) != 0) return -1;
    return (int)fread(buf, 1, len, f);
}

// Builds a minimal PARAM.SFO with TITLE and DISC_ID.
static int make_sfo(unsigned char *s, const char *title, const char *id) {
    memset(s, 0, 512);
    memcpy(s, "\0PSF", 4);
    s[4] = 1; s[5] = 1;                 // version 1.1
    unsigned int key_tab = 20 + 2 * 16, data_tab = key_tab + 16;
    s[8] = key_tab; s[12] = data_tab; s[16] = 2;
    const char *keys = "DISC_ID\0TITLE\0";
    memcpy(s + key_tab, keys, 14);
    // entry 0: DISC_ID at key 0, data 0, len 16
    unsigned char *e = s + 20;
    e[0] = 0; e[2] = 0x04; e[3] = 0x02; e[4] = (unsigned char)(strlen(id) + 1); e[8] = 16; e[12] = 0;
    strcpy((char *)s + data_tab, id);
    // entry 1: TITLE at key 8, data 16, len strlen+1
    e = s + 36;
    e[0] = 8; e[2] = 0x04; e[3] = 0x02; e[4] = (unsigned char)(strlen(title) + 1); e[8] = 128; e[12] = 16;
    strcpy((char *)s + data_tab + 16, title);
    return data_tab + 16 + 128;
}

int main(int argc, char **argv) {
    unsigned char sfo[512];
    char out[128];
    int size = make_sfo(sfo, "Metal Gear Ac!d", "ULUS10006");

    CHECK(sfo_get_string(sfo, size, "TITLE", out, sizeof(out)) == 0 && !strcmp(out, "Metal Gear Ac!d"));
    CHECK(sfo_get_string(sfo, size, "DISC_ID", out, sizeof(out)) == 0 && !strcmp(out, "ULUS10006"));
    CHECK(sfo_get_string(sfo, size, "CATEGORY", out, sizeof(out)) < 0);
    CHECK(sfo_get_string(sfo, size, "TITLE", out, 6) == 0 && !strcmp(out, "Metal"));   // truncated safely
    sfo[1] = 'X';
    CHECK(sfo_get_string(sfo, size, "TITLE", out, sizeof(out)) < 0);                   // bad magic

    // A minimal EBOOT.PBP: header, then PARAM.SFO, then (empty) ICON0
    {
        static unsigned char pbp[1024];
        memset(pbp, 0, sizeof(pbp));
        int sfo_len = make_sfo(pbp + 40, "My Homebrew", "ULUS00000");
        memcpy(pbp, "\0PBP", 4);
        pbp[4] = 0; pbp[5] = 0; pbp[6] = 1;          // version
        pbp[8] = 40;                                 // PARAM.SFO offset
        pbp[12] = (unsigned char)(40 + sfo_len);     // ICON0 offset (end of SFO)
        FILE *f = tmpfile();
        fwrite(pbp, 1, 40 + sfo_len, f);
        char title[64], cat[8];
        CHECK(pbp_get_info(file_read, f, title, sizeof(title), cat, sizeof(cat)) == 0);
        CHECK(!strcmp(title, "My Homebrew") && cat[0] == '\0');   // no CATEGORY key
        char disc[16];
        CHECK(pbp_get_string(file_read, f, "DISC_ID", disc, sizeof(disc)) == 0 && !strcmp(disc, "ULUS00000"));
        CHECK(pbp_get_string(file_read, f, "CATEGORY", disc, sizeof(disc)) < 0);
        pbp[1] = 'X';
        rewind(f); fwrite(pbp, 1, 40 + sfo_len, f); fflush(f);
        CHECK(pbp_get_info(file_read, f, title, sizeof(title), cat, sizeof(cat)) == -2);
        fclose(f);
    }

    for (int i = 1; i < argc; i++) {
        FILE *f = fopen(argv[i], "rb");
        if (!f) { printf("cannot open %s\n", argv[i]); fails++; continue; }
        char title[128], id[16];
        int r = iso_get_info(file_read, f, title, sizeof(title), id, sizeof(id));
        char ver[16] = "";
        iso_get_string(file_read, f, "DISC_VERSION", ver, sizeof(ver));
        fclose(f);
        if (r == 0) printf("%-10s %-6s %s\n", id, ver, title);
        else        { printf("error %d: %s\n", r, argv[i]); fails++; }
    }

    printf(fails ? "%d test(s) FAILED\n" : "All tests passed\n", fails);
    return fails != 0;
}
