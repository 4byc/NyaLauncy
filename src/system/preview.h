#ifndef PREVIEW_H
#define PREVIEW_H
// Starts the SND0.AT3 of an ISO or EBOOT.PBP, looping. Stops any preview
// already playing. Returns <0 if there is none or it is turned off.
int preview_play(const char *path);
// Stops the preview and frees its memory. Safe to call any time.
void preview_stop(void);
#endif
