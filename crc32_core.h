// CRC-32 (the zlib/PNG one), used to check that a copied game matches the
// original. No PSP calls here, so it is tested on a PC (tests/test_crc32_core.c).
#ifndef CRC32_CORE_H
#define CRC32_CORE_H

// Continues a CRC over `len` more bytes. Start with crc = 0.
unsigned int crc32_update(unsigned int crc, const void *data, unsigned int len);

#endif
