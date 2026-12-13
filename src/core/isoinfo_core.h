// Reads the game title and ID from PSP_GAME/PARAM.SFO inside a plain ISO
// (ISO 9660) image. No PSP dependencies, so it can be tested on a PC.
#ifndef ISOINFO_CORE_H
#define ISOINFO_CORE_H

// Reads `len` bytes at byte `offset` of the image into `buf`.
// Returns the number of bytes read, or <0 on error.
typedef int (*iso_read_fn)(void *ctx, unsigned int offset, void *buf, unsigned int len);

// Fills `title` and `id` (either may be NULL). Returns 0 on success, <0 if the
// image is not a plain ISO or has no readable PARAM.SFO.
int iso_get_info(iso_read_fn rd, void *ctx, char *title, int title_cap, char *id, int id_cap);

// Reads one string from the ISO's PARAM.SFO, e.g. "DISC_VERSION".
// Returns 0 on success, <0 if missing or not a plain ISO.
int iso_get_string(iso_read_fn rd, void *ctx, const char *key, char *out, int cap);

// Reads TITLE and CATEGORY (e.g. "MG" homebrew, "ME" PS1, "EG" PSN) from the
// PARAM.SFO inside an EBOOT.PBP. Either output may be NULL.
// Returns 0 on success, <0 if it is not a PBP or has no PARAM.SFO.
int pbp_get_info(iso_read_fn rd, void *ctx, char *title, int title_cap, char *category, int cat_cap);

// Reads one PARAM.SFO string `key` (e.g. "DISC_ID") from an EBOOT.PBP.
// Returns 0 on success, <0 if it is not a PBP or has no such key.
int pbp_get_string(iso_read_fn rd, void *ctx, const char *key, char *out, int cap);

// Looks up a string `key` (e.g. "TITLE") in a PARAM.SFO blob.
// Returns 0 on success, <0 if missing or malformed.
int sfo_get_string(const unsigned char *sfo, int size, const char *key, char *out, int cap);

// Where ICON0.PNG is: inside a plain ISO (PSP_GAME/ICON0.PNG) or an
// EBOOT.PBP. Returns 0 and the byte offset and size, or <0 if there is none.
// Any file in PSP_GAME of a plain ISO, e.g. "SND0.AT3".
int iso_find_file(iso_read_fn rd, void *ctx, const char *name, unsigned int *off, unsigned int *size);

// The same for any top-level folder of the ISO, e.g. dir "UMD_VIDEO",
// name "ICON0.PNG". Returns 0 on success, <0 if it is not there.
int iso_find_in(iso_read_fn rd, void *ctx, const char *dir, const char *name, unsigned int *off, unsigned int *size);

// A UMD Video ISO has UMD_VIDEO/PLAYLIST.UMD. Fills `title` from
// UMD_VIDEO/PARAM.SFO when it has one. Returns 1 if it is a UMD Video.
int iso_video_info(iso_read_fn rd, void *ctx, char *title, int title_cap);
// One part of an EBOOT.PBP.
enum { PBP_SFO, PBP_ICON0, PBP_ICON1, PBP_PIC0, PBP_PIC1, PBP_SND0, PBP_PSP };
int pbp_find_entry(iso_read_fn rd, void *ctx, int entry, unsigned int *off, unsigned int *size);

#endif
