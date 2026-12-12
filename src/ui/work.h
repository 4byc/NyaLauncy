// Progress screen for long jobs (copy, move, delete, check, backup,
// restore): a bar, the file being handled, and Nya animated at the bottom
// doing the job. When the job ends, work_done() shows the result and waits
// for X, so the user always sees what was done before the menu comes back.
#ifndef WORK_H
#define WORK_H

#include "ui.h"

enum { WORK_COPY, WORK_DELETE, WORK_CHECK };

// Clears the screen for a job. `what` is one line about it (e.g. the file
// name); `from` and `to` label the two ends Nya walks between, e.g. "INT"
// and "MS" (for WORK_DELETE `to` is ignored: Nya walks to the bin).
void work_begin(const char *title, const char *what, int kind, const char *from, const char *to);

// Switches the animation, e.g. from copying to checking.
void work_kind(int kind);

// The progress bar, 0-100. Also moves Nya along.
void work_bar(const char *label, int pct, const char *suffix);

// Shows the file being handled. Usable as an fs_progress_fn.
void work_file(const char *path);

// Moves Nya along; cheap, so it can be called for every chunk copied.
void work_tick(void);

// Shows the result with Nya happy or sad, waits for X or O, and returns
// `result` so the caller can still show it.
UiNote work_done(UiNote result);

#endif
