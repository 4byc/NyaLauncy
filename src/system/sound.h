// Small chiptune sound effects, synthesized in code (no audio files).
// Sounds play on a background thread; a new sound replaces the one playing.
#ifndef SOUND_H
#define SOUND_H

enum { SND_MOVE, SND_OK, SND_BACK, SND_ERROR, SND_MEOW, SND_COUNT };

void sound_init(void);          // starts the audio thread; safe to call once
void sound_play(int id);        // does nothing while sound is off

#endif
