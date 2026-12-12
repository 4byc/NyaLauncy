#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <stdio.h>
#include <string.h>
#include "ui.h"
#include "lang.h"
#include "sound.h"
#include "work.h"

#define printf pspDebugScreenPrintf

#define BAR_Y   10
#define FILE_Y  12
#define ART_X   2
#define ART_Y   17
#define LANE    40                      // steps Nya walks between the two ends
#define STEP_US 100000                  // Nya moves 10 times a second

static int kind;
static char from[8], to[8];
static SceInt64 started, last_draw;

static void art_line(int y, int pos, const char *s, int col) {
    pspDebugScreenSetXY(ART_X, y);
    ui_color(col, COL_BG);
    printf("%*s%-*s", 6 + pos, "", LANE + 14 - pos, s);
}

static void draw_lane(int active) {
    pspDebugScreenSetXY(ART_X, ART_Y + 2);
    ui_color(COL_ACCENT2, COL_BG); printf("[%-3.3s]", from);
    ui_color(active ? COL_GOOD : COL_LINE, COL_BG);
    for (int i = 0; i < LANE + 5; i++) printf(kind == WORK_CHECK ? "." : "=");
    ui_color(COL_ACCENT2, COL_BG); printf("[%-3.3s]", kind == WORK_DELETE ? L("bin", "tong") : to);
    ui_color(COL_TEXT, COL_BG);
}

static void draw_art(int tick) {
    int pos;
    const char *face;
    if (kind == WORK_CHECK) {                           // walks slowly, looking closely
        int cyc = (tick / 2) % (LANE * 2);
        pos = cyc < LANE ? cyc : LANE * 2 - 1 - cyc;
        face = (tick / 4) % 2 ? "( o.o )-o" : "( O.O )-o";
    } else {
        int cyc = tick % (LANE * 2);
        int carrying = cyc < LANE;                      // a full box out, empty-handed back
        pos = carrying ? cyc : LANE * 2 - 1 - cyc;
        if (kind == WORK_DELETE) face = carrying ? "( >_< )[x]" : "( ^w^ )";
        else                     face = carrying ? "( ^w^ )[#]" : "( ^w^ )";
    }
    art_line(ART_Y,     pos, " /\\_/\\", COL_ACCENT);
    art_line(ART_Y + 1, pos, face, COL_TEXT);
    draw_lane(1);
}

void work_tick(void) {
    SceInt64 now = sceKernelGetSystemTimeWide();
    if (now - last_draw < STEP_US) return;
    last_draw = now;
    draw_art((int)((now - started) / STEP_US));
}

void work_begin(const char *title, const char *what, int k, const char *a, const char *b) {
    kind = k;
    snprintf(from, sizeof(from), "%s", a ? a : "");
    snprintf(to, sizeof(to), "%s", b ? b : "");
    ui_header(title);
    ui_color(COL_ACCENT2, COL_BG);
    printf(" %.64s\n", what ? what : "");
    ui_footer(L("Please wait, keep the PSP on", "Tunggu, jangan matikan PSP"));
    started = sceKernelGetSystemTimeWide();
    last_draw = 0;
    work_tick();
}

void work_kind(int k) {
    kind = k;
    last_draw = 0;
    work_tick();
}

void work_bar(const char *label, int pct, const char *suffix) {
    ui_bar(2, BAR_Y, label, pct, suffix, 1);
    work_tick();
}

void work_file(const char *path) {
    pspDebugScreenSetXY(2, FILE_Y);
    ui_color(COL_DIM, COL_BG);
    printf("%-64.64s", path);
    work_tick();
}

UiNote work_done(UiNote result) {
    const char *face = result.kind == NOTE_ERROR ? "( ;_; )"
                     : result.kind == NOTE_WARN  ? "( o.o ) ?"
                     : result.kind == NOTE_OK    ? "( ^w^ ) b" : "( -.- )";
    art_line(ART_Y,     LANE / 2, " /\\_/\\", COL_ACCENT);
    art_line(ART_Y + 1, LANE / 2, face, COL_TEXT);
    draw_lane(0);
    ui_note(result);
    ui_footer(L("X OK", "X OK"));
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & (PSP_CTRL_CROSS | PSP_CTRL_CIRCLE)) break;
        sceDisplayWaitVblankStart();
    }
    return result;
}
