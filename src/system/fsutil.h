// File helpers shared by every screen, including crash-safe writes.
#ifndef FSUTIL_H
#define FSUTIL_H

int  fs_exists(const char *path);

// Reads up to cap bytes. Returns the byte count, -1 if the file cannot be
// opened, -2 if it is too big for the buffer.
int  fs_read(const char *path, void *buf, int cap);

// Like fs_read, but falls back to the .BAK copy (see fs_write_safe) when the
// file itself is missing or empty.
int  fs_read_or_backup(const char *path, void *buf, int cap);

// Crash-safe write. The data goes to NAME.TMP first; only when that is
// complete is the old file kept as NAME.BAK and NAME.TMP renamed to NAME.
// A power loss or crash part-way therefore leaves either the old file, the
// new one, or the .BAK copy, never a half-written file.
// Returns 0 on success, <0 on failure (the original file is left in place).
int  fs_write_safe(const char *path, const void *data, int len);

// Copies a file in small chunks (low memory) to `dst` via DST.TMP, so a
// failed copy never replaces `dst`. Returns 0 on success.
int  fs_copy(const char *src, const char *dst);

// 1 if both files exist and have identical contents.
int  fs_same(const char *a, const char *b);

// ---------- folders ----------
// Called with each path as it is copied or deleted (for progress display).
typedef void (*fs_progress_fn)(const char *path);

int  fs_is_dir(const char *path);
// Total size in bytes of a file or a whole folder.
long long fs_tree_size(const char *path);
// Copies a file or folder (recursively) to `dst`, which must not exist yet
// and must not be inside `src`. Returns 0 on success.
int  fs_copy_tree(const char *src, const char *dst, fs_progress_fn cb);
// Deletes a file or folder recursively. Returns 0 on success.
int  fs_delete_tree(const char *path, fs_progress_fn cb);
// Moves a file or folder: a rename on the same storage, else copy + delete.
int  fs_move_tree(const char *src, const char *dst, fs_progress_fn cb);

// Replaces the extension of `path` (e.g. ".TXT" -> ".BAK").
void fs_with_ext(const char *path, const char *ext, char *out, int cap);

// The debug font only has ASCII: removes other bytes and trailing spaces.
void text_ascii(char *s);

#endif
