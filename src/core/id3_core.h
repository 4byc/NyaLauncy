#ifndef ID3_CORE_H
#define ID3_CORE_H
typedef struct { char title[64], artist[48], album[48]; } Id3Info;
// Size of the ID3v2 tag at the start of an MP3 (0 if none).
int id3_size(const unsigned char *buf, unsigned int len);
// Reads title, artist and album from the start of an MP3 (ID3v2.3/2.4).
// Returns how many were found, or -1 without a tag.
int id3_parse(const unsigned char *buf, unsigned int len, Id3Info *info);
// Finds the cover picture (APIC frame): where its image data (JPEG/PNG)
// starts in buf and its size. Returns 0, or -1 if there is none.
int id3_picture(const unsigned char *buf, unsigned int len, unsigned int *off, unsigned int *size);
#endif
