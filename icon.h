// Game icons (ICON0.PNG, 144x80) drawn straight onto the text screen.
#ifndef ICON_H
#define ICON_H

#define ICON_W 144
#define ICON_H_PX 80

// Loads the icon of an ISO or EBOOT.PBP into the icon slot. Returns 0, or
// <0 if the file has none (CSO/ZSO are compressed and have no icon here).
int icon_load(const char *path);

// Draws the loaded icon with its top-left corner at pixel (x, y), scaled by
// half if `half` is set. Draws Nya's face in a box if no icon is loaded.
void icon_draw(int x, int y, int half);

// Frees the icon memory.
void icon_free(void);

#endif
