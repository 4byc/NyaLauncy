// Game title cache (NYALIB.TXT): remembers each ISO's title and disc ID, so
// the game list does not have to open every ISO again. An entry is used only
// while the file still has the same size and modification time.
// No PSP calls here, so it is tested on a PC (tests/test_library_core.c).
#ifndef LIBRARY_CORE_H
#define LIBRARY_CORE_H

#define LIB_MAX       256
#define LIB_PATH_LEN  256
#define LIB_TEXT_MAX  (LIB_MAX * 360)

typedef struct {
    char path[LIB_PATH_LEN];
    char id[12];
    char title[64];
    unsigned long long size;
    unsigned int stamp;         // modification time, packed (lib_stamp)
} LibEntry;

typedef struct {
    LibEntry e[LIB_MAX];
    int count;
    int dirty;                  // changed since it was loaded
} Library;

// Packs a date and time into one number for comparing.
unsigned int lib_stamp(int year, int month, int day, int hour, int min, int sec);

// Reads the cache text. Bad lines are skipped. Returns the number of entries.
int lib_parse(Library *lib, const char *text);

// Writes the cache text. Returns its length, or -1 if `cap` is too small.
int lib_format(const Library *lib, char *out, int cap);

// The entry for `path`, only if size and stamp still match. NULL otherwise.
const LibEntry *lib_find(const Library *lib, const char *path, unsigned long long size, unsigned int stamp);

// Adds or replaces the entry for `path`. Characters that would break the
// format ('|' and line breaks) are replaced by spaces. Returns 0, or -1 if full.
int lib_put(Library *lib, const char *path, const char *id, const char *title,
            unsigned long long size, unsigned int stamp);

// Drops entries whose path is not in `keep` (the files found by this scan).
void lib_prune(Library *lib, const char *const *keep, int keep_count);

#endif
