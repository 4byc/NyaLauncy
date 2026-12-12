#ifndef PLAYER_H
#define PLAYER_H
// Music player engine (MP3 through the PSP's hardware decoder, in a thread).

enum { PLAYER_NORMAL, PLAYER_REPEAT_ALL, PLAYER_REPEAT_ONE, PLAYER_SHUFFLE, PLAYER_MODES };
#define PLAYER_BANDS 12             // visualizer bars

// Finds MP3s in ef0:/MUSIC (and ms0:/MUSIC if with_ms), two folders deep.
int  player_scan(int with_ms);
int  player_count(void);
const char *player_path(int i);
void player_title(int i, char *out, int cap);

int  player_play(int i);            // starts track i (or switches to it)
void player_stop(void);             // safe any time; call before starting a game
// USB mode on/off: a song held in memory keeps playing; the next one waits.
void player_storage_busy(int busy);
int  player_in_memory(void);
void player_pause(void);            // toggles
void player_skip(int forward);
int  player_current(void);          // playing track, -1 if none
int  player_paused(void);
int  player_active(void);
void player_time(int *pos, int *dur);   // seconds; dur is estimated from the bitrate
int  player_mode(void);
void player_set_mode(int m);
int  player_error(int *stage);      // why the last track failed (0 = fine), also in MUSIC.LOG
// Tags of the playing song (empty strings if it has none).
#include "id3_core.h"
const Id3Info *player_meta(void);
int  player_upcoming(void);        // the song that plays next, -1 if none
int  player_level(int band);        // 0..255, loudness for the visualizer
#endif
