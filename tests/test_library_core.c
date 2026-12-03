// Game title cache tests on a PC:
//   gcc -I.. test_library_core.c ../library_core.c -o test_library && ./test_library
#include <stdio.h>
#include <string.h>
#include "library_core.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

static Library a, b;
static char text[LIB_TEXT_MAX];

int main(void) {
    unsigned int s1 = lib_stamp(2026, 12, 3, 21, 30, 5);
    unsigned int s2 = lib_stamp(2026, 12, 3, 21, 30, 6);
    CHECK(s1 != s2);
    CHECK(lib_stamp(2026, 1, 1, 0, 0, 0) < lib_stamp(2026, 1, 2, 0, 0, 0));

    // Put, find, and the size/stamp check
    memset(&a, 0, sizeof(a));
    CHECK(lib_put(&a, "ef0:/ISO/P3P.iso", "ULUS10512", "Persona 3 Portable", 1929379840ULL, s1) == 0);
    CHECK(lib_put(&a, "ms0:/ISO/RPG/Jeanne.iso", "ULUS10281", "Jeanne d'Arc", 5000000000ULL, s2) == 0);
    CHECK(a.count == 2 && a.dirty);
    CHECK(lib_find(&a, "ef0:/ISO/P3P.iso", 1929379840ULL, s1) != NULL);
    CHECK(lib_find(&a, "ef0:/ISO/P3P.iso", 1929379841ULL, s1) == NULL);     // size changed
    CHECK(lib_find(&a, "ef0:/ISO/P3P.iso", 1929379840ULL, s2) == NULL);     // file replaced
    CHECK(lib_find(&a, "ef0:/ISO/none.iso", 1, s1) == NULL);

    // Replacing keeps one entry
    CHECK(lib_put(&a, "ef0:/ISO/P3P.iso", "ULUS10512", "P3P", 1929379840ULL, s2) == 0);
    CHECK(a.count == 2 && !strcmp(lib_find(&a, "ef0:/ISO/P3P.iso", 1929379840ULL, s2)->title, "P3P"));

    // Characters that would break the format are cleaned
    CHECK(lib_put(&a, "ef0:/ISO/x.iso", "ID|X", "Bad|Title\nNext", 10, s1) == 0);
    const LibEntry *x = lib_find(&a, "ef0:/ISO/x.iso", 10, s1);
    CHECK(x && !strcmp(x->title, "Bad Title Next") && !strcmp(x->id, "ID X"));

    // Round trip, including a size over 4 GB
    int len = lib_format(&a, text, sizeof(text));
    CHECK(len > 0);
    lib_parse(&b, text);
    CHECK(b.count == 3 && !b.dirty);
    const LibEntry *j = lib_find(&b, "ms0:/ISO/RPG/Jeanne.iso", 5000000000ULL, s2);
    CHECK(j && !strcmp(j->id, "ULUS10281") && !strcmp(j->title, "Jeanne d'Arc"));

    // Empty title and ID survive
    memset(&a, 0, sizeof(a));
    lib_put(&a, "ef0:/ISO/game.cso", "", "", 123, s1);
    lib_format(&a, text, sizeof(text));
    lib_parse(&b, text);
    CHECK(b.count == 1 && b.e[0].title[0] == '\0' && b.e[0].id[0] == '\0');

    // Damaged text: no version, bad numbers, too few fields, CRLF
    lib_parse(&b, "ef0:/ISO/a.iso|A|A|1|1\n");
    CHECK(b.count == 0);                                    // no version line
    lib_parse(&b, "v=1\r\nef0:/ISO/a.iso|A|Title A|100|7\r\nbroken line\r\n"
                  "ef0:/ISO/b.iso|B|B|12x|7\r\nef0:/ISO/c.iso|C|C||7\r\n|X|X|1|1\r\nef0:/ISO/d.iso|D|D|5|9");
    CHECK(b.count == 2);
    CHECK(lib_find(&b, "ef0:/ISO/a.iso", 100, 7) && !strcmp(lib_find(&b, "ef0:/ISO/a.iso", 100, 7)->title, "Title A"));
    CHECK(lib_find(&b, "ef0:/ISO/d.iso", 5, 9) != NULL);    // last line without newline
    lib_parse(&b, "");
    CHECK(b.count == 0);
    lib_parse(&b, NULL);
    CHECK(b.count == 0);

    // Prune drops games that are gone
    memset(&a, 0, sizeof(a));
    lib_put(&a, "p1", "", "1", 1, 1);
    lib_put(&a, "p2", "", "2", 1, 1);
    lib_put(&a, "p3", "", "3", 1, 1);
    a.dirty = 0;
    const char *keep[] = { "p3", "p1" };
    lib_prune(&a, keep, 2);
    CHECK(a.count == 2 && a.dirty && !strcmp(a.e[0].path, "p1") && !strcmp(a.e[1].path, "p3"));
    a.dirty = 0;
    lib_prune(&a, keep, 2);
    CHECK(!a.dirty);

    // Full cache and a too-small output buffer
    memset(&a, 0, sizeof(a));
    char p[32];
    for (int i = 0; i < LIB_MAX; i++) { snprintf(p, sizeof(p), "ef0:/ISO/g%03d.iso", i); CHECK(lib_put(&a, p, "ULUS00000", "A long enough title for size", 1ULL << 32, s1) == 0); }
    CHECK(lib_put(&a, "ef0:/ISO/one-more.iso", "", "", 1, 1) == -1);
    CHECK(lib_format(&a, text, sizeof(text)) > 0);          // a full cache fits LIB_TEXT_MAX
    CHECK(lib_format(&a, text, 100) == -1);
    CHECK(lib_put(&a, "", "", "", 1, 1) == -1);

    if (fails == 0) printf("library_core: all tests passed\n");
    return fails != 0;
}
