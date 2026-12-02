// PLUGINS.TXT parser tests on a PC: gcc -I.. test_plugins_core.c ../plugins_core.c
#include <stdio.h>
#include <string.h>
#include "plugins_core.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

static PluginFile f;
static PluginEntry e[16];
static char out[PC_MAX_LINES * PC_LINE_LEN];

int main(void) {
    const char *src =
        "# comment, with, commas\r\n"
        "game, ms0:/SEPLUGINS/cwcheat.prx, on\r\n"
        "\r\n"
        "  vsh ,  ef0:/SEPLUGINS/cxmb.prx ,OFF\r\n"
        "pops, ms0:/x.prx, 1\r\n"
        "broken line without commas\r\n"
        "game, a.prx, maybe\r\n"
        "game, a, b, on\r\n";

    CHECK(pc_load(&f, src, (int)strlen(src)) == 0);
    CHECK(f.line_count == 8);
    CHECK(f.crlf == 1);

    int n = pc_parse(&f, e, 16);
    CHECK(n == 3);
    CHECK(!strcmp(e[0].runlevel, "game") && !strcmp(e[0].path, "ms0:/SEPLUGINS/cwcheat.prx") && e[0].enabled == 1 && e[0].line == 1);
    CHECK(!strcmp(e[1].runlevel, "vsh") && !strcmp(e[1].path, "ef0:/SEPLUGINS/cxmb.prx") && e[1].enabled == 0 && e[1].line == 3);
    CHECK(e[2].enabled == 1 && e[2].line == 4);

    // Toggle: only the toggled lines change, everything else stays intact
    e[0].enabled = 0; pc_apply(&f, &e[0]);
    e[1].enabled = 1; pc_apply(&f, &e[1]);
    int len = pc_serialize(&f, out, sizeof(out));
    const char *expect =
        "# comment, with, commas\r\n"
        "game, ms0:/SEPLUGINS/cwcheat.prx, off\r\n"
        "\r\n"
        "vsh, ef0:/SEPLUGINS/cxmb.prx, on\r\n"
        "pops, ms0:/x.prx, 1\r\n"
        "broken line without commas\r\n"
        "game, a.prx, maybe\r\n"
        "game, a, b, on\r\n";
    CHECK(len == (int)strlen(expect));
    CHECK(!strcmp(out, expect));

    // Round trip: serialized output parses back to the same values
    CHECK(pc_load(&f, out, len) == 0);
    CHECK(pc_parse(&f, e, 16) == 3 && e[0].enabled == 0 && e[1].enabled == 1);

    // LF only, no trailing newline
    const char *lf = "game, a.prx, on\nvsh, b.prx, off";
    CHECK(pc_load(&f, lf, (int)strlen(lf)) == 0 && f.crlf == 0 && f.line_count == 2);
    len = pc_serialize(&f, out, sizeof(out));
    CHECK(!strcmp(out, "game, a.prx, on\nvsh, b.prx, off\n"));

    // Example lines from the ARK-4/ARK-5 wikis (space-separated game IDs, enable/disable)
    const char *ark =
        "ULUS10041 ULES00502, ms0:/seplugins/cheatdevice_remastered.prx, on\n"
        "xmb, ms0:/SEPLUGINS/cxmb.prx, enable\n"
        "always, ms0:/psplink/psplink.prx, disable\n";
    CHECK(pc_load(&f, ark, (int)strlen(ark)) == 0);
    CHECK(pc_parse(&f, e, 16) == 3);
    CHECK(!strcmp(e[0].runlevel, "ULUS10041 ULES00502") && e[0].enabled == 1);
    CHECK(e[1].enabled == 1 && e[2].enabled == 0);

    // Empty file
    CHECK(pc_load(&f, "", 0) == 0 && f.line_count == 0 && pc_parse(&f, e, 16) == 0);

    // Overlong lines are rejected (the file is left untouched)
    static char big[PC_LINE_LEN + 10];
    memset(big, 'a', sizeof(big) - 1);
    CHECK(pc_load(&f, big, (int)strlen(big)) == -1);

    // Small buffer: serialize fails safely
    pc_load(&f, "game, a.prx, on\n", 16);
    CHECK(pc_serialize(&f, out, 5) == -1);

    printf(fails ? "%d test(s) FAILED\n" : "All tests passed\n", fails);
    return fails != 0;
}
