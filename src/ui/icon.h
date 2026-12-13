// Game pictures drawn straight onto the text screen: ICON0.PNG (144x80)
// and PIC1.PNG (480x272, the XMB background), each in its own slot.
#ifndef ICON_H
#define ICON_H

// PIC_CARD0.. hold the ICON0s of the game cards on Home.
enum { PIC_ICON0, PIC_PIC1, PIC_CARD0, PIC_SLOTS = PIC_CARD0 + 6 };

// Loads a picture of an ISO or EBOOT.PBP into its slot. Returns 0, or <0
// if the file has none (CSO/ZSO are compressed: no pictures for them).
// Loading the same file again is free.
int icon_load(int slot, const char *path);

// Draws a slot scaled to w x h with its top-left corner at pixel (x, y).
// An empty slot draws a plain frame, so an old picture never stays behind.
void icon_draw(int slot, int x, int y, int w, int h);

// 1 if the slot already holds (or has looked for) the picture of path.
int icon_is(int slot, const char *path);

// Fades every following icon_draw(): 255 = solid (the default).
void icon_set_alpha(int a);

// Decodes a PNG or JPEG in memory to RGBA; NULL if it cannot.
unsigned char *icon_decode(const unsigned char *data, int len, int *w, int *h);
void icon_image_free(unsigned char *px);

// Frees one slot.
void icon_free(int slot);

#endif
