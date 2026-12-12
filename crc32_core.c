#include "crc32_core.h"

static unsigned int table[256];
static int table_ready;

static void make_table(void) {
    for (unsigned int i = 0; i < 256; i++) {
        unsigned int c = i;
        for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        table[i] = c;
    }
    table_ready = 1;
}

unsigned int crc32_update(unsigned int crc, const void *data, unsigned int len) {
    if (!table_ready) make_table();
    const unsigned char *p = (const unsigned char *)data;
    crc = ~crc;
    while (len--) crc = table[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}
