// Search: an on-screen keyboard on the left, matching names on the right,
// updated as you type.
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include "ui.h"
#include "lang.h"
#include "search.h"

#define printf pspDebugScreenPrintf
#define KCOLS 6
static const char keys[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -";   // then DEL, OK
#define NKEYS ((int)sizeof(keys) - 1)
#define K_DEL NKEYS
#define K_OK  (NKEYS + 1)
#define KTOTAL (NKEYS + 2)
#define RES_X 24
#define RES_ROWS 18

int search_match(const char *name, const char *q) {
    if (!q[0]) return 1;
    size_t n = strlen(q);
    for (const char *p = name; *p; p++)
        if (!strncasecmp(p, q, n)) return 1;
    return 0;
}

int search_screen(char *q, int cap, const char *const *names, int count) {
    char work[32];
    snprintf(work, sizeof(work), "%s", q);
    int k = 0, dirty = 1;
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) dirty = 1;
        if (p & PSP_CTRL_CIRCLE) return 0;
        int row = k / KCOLS, col = k % KCOLS, rows = (KTOTAL + KCOLS - 1) / KCOLS;
        if (p & PSP_CTRL_LEFT)  { k = row * KCOLS + (col + KCOLS - 1) % KCOLS; dirty = 1; }
        if (p & PSP_CTRL_RIGHT) { k = row * KCOLS + (col + 1) % KCOLS; dirty = 1; }
        if (p & PSP_CTRL_UP)    { k = ((row + rows - 1) % rows) * KCOLS + col; dirty = 1; }
        if (p & PSP_CTRL_DOWN)  { k = ((row + 1) % rows) * KCOLS + col; dirty = 1; }
        if (k >= KTOTAL) k = KTOTAL - 1;
        int len = strlen(work);
        if (p & PSP_CTRL_SQUARE) { if (len) work[len - 1] = '\0'; dirty = 1; }
        if (p & PSP_CTRL_START) k = K_OK;
        if (p & (PSP_CTRL_CROSS | PSP_CTRL_START)) {
            if (k == K_OK) { snprintf(q, cap, "%s", work); return 1; }
            if (k == K_DEL) { if (len) work[len - 1] = '\0'; }
            else if (len < (int)sizeof(work) - 1 && len < cap - 1) { work[len] = keys[k]; work[len + 1] = '\0'; }
            dirty = 1;
        }
        if (dirty) {
            dirty = 0;
            ui_header(L("Search", "Cari"));
            ui_color(COL_TEXT, COL_BG);
            printf(" > ");
            ui_color(COL_ACCENT2, COL_BG); printf("%s", work);
            ui_color(COL_ACCENT, COL_BG);  printf("_");
            for (int i = 0; i < KTOTAL; i++) {
                pspDebugScreenSetXY(2 + (i % KCOLS) * 3, UI_ROW_CONTENT + 2 + (i / KCOLS) * 2);
                int s = i == k;
                ui_color(s ? COL_TITLE : COL_TEXT, s ? COL_SEL : COL_BG);
                if (i == K_DEL)      printf("DEL");
                else if (i == K_OK)  printf(" OK");
                else if (keys[i] == ' ') printf(" _ ");
                else printf(" %c ", keys[i]);
            }
            int shown = 0, total = 0;
            for (int i = 0; i < count; i++) {
                if (!search_match(names[i], work)) continue;
                total++;
                if (shown < RES_ROWS) {
                    pspDebugScreenSetXY(RES_X, UI_ROW_CONTENT + 2 + shown++);
                    ui_color(COL_TEXT, COL_BG);
                    printf("%-42.42s", names[i]);
                }
            }
            pspDebugScreenSetXY(RES_X, UI_ROW_CONTENT);
            ui_color(COL_DIM, COL_BG);
            printf(L("%d found", "%d ditemukan"), total);
            ui_footer(L("X type   [] delete   START done   O cancel", "X ketik   [] hapus   START selesai   O batal"));
        }
        sceDisplayWaitVblankStart();
    }
}
