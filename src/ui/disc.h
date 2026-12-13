#ifndef DISC_H
#define DISC_H
// A spinning vinyl record with the song's cover as its label (Nerd Mode).

// Reads the cover of an MP3 (free if it is the same file as last time).
void disc_load(const char *path);
// 1 if the song has a cover; else the label uses the theme's colors.
int  disc_has_cover(void);
// Reads the cover again next time (e.g. after the theme changed).
void disc_forget(void);
// The record (grooves, shine), radius r around (cx, cy). Draw once.
void disc_draw_record(int cx, int cy, int r);
// The label turned by angle (radians). Draw every frame or two.
void disc_draw_label(int cx, int cy, int r, float angle);
#endif
