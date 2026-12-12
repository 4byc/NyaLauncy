#ifndef FX_H
#define FX_H
// Theme effects around Nya (petals, stars, fireflies, green rain).
// Sets the pixel area they live in and how many there are.
void fx_area(int x0, int y0, int x1, int y1, int n);
// Moves them one step; call once per frame or two. Off with Reduce motion.
void fx_step(void);
// Removes them from the screen (they come back on the next fx_step).
void fx_clear(void);
#endif
