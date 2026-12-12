// CRC-32 tests on a PC: gcc -I.. test_crc32_core.c ../crc32_core.c
#include <stdio.h>
#include <string.h>
#include "crc32_core.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

int main(void) {
    CHECK(crc32_update(0, "", 0) == 0);
    CHECK(crc32_update(0, "123456789", 9) == 0xCBF43926u);          // the standard check value
    // Done in pieces it gives the same result as in one go
    unsigned int c = crc32_update(0, "1234", 4);
    c = crc32_update(c, "56789", 5);
    CHECK(c == 0xCBF43926u);
    // One changed byte changes the CRC
    CHECK(crc32_update(0, "123456780", 9) != 0xCBF43926u);
    printf(fails ? "%d test(s) FAILED\n" : "All tests passed\n", fails);
    return fails != 0;
}
