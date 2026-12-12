// Startup intro: Nya walks in, the name types itself out, Nya winks.
// About 1.5 seconds; any button skips it. Off with Settings > Intro.
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <string.h>
#include "ui.h"
#include "config.h"
#include "intro.h"
#include "fx.h"

#define printf pspDebugScreenPrintf
#define ROW 13
#define MID 30                          // where Nya stops

static int skipped(void) {
    SceCtrlData pad;
    sceCtrlPeekBufferPositive(&pad, 1);
    return (pad.Buttons & 0xFFFF) != 0;
}

static void nya_at(int x, const char *face) {
    pspDebugScreenSetXY(0, ROW);     ui_color(COL_ACCENT, COL_BG); printf("%*s /\\_/\\ %*s", x, "", 60 - x, "");
    pspDebugScreenSetXY(0, ROW + 1); ui_color(COL_ACCENT, COL_BG); printf("%*s%s%*s", x, "", face, 60 - x, "");
    pspDebugScreenSetXY(0, ROW + 2); ui_color(COL_ACCENT, COL_BG); printf("%*s > ^ < %*s", x, "", 60 - x, "");
}

// Waits n frames; returns 1 if a button was pressed.
static int wait_frames(int n) {
    for (int i = 0; i < n; i++) {
        if (skipped()) return 1;
        fx_step();
        sceDisplayWaitVblankStart();
    }
    return 0;
}

void intro_play(void) {
    if (!g_intro) return;
    ui_color(COL_TEXT, COL_BG);
    pspDebugScreenClear();
    // Buttons still held from the boot (e.g. SELECT) must not skip at once
    for (int i = 0; i < 30 && skipped(); i++) sceDisplayWaitVblankStart();
    fx_area(0, 0, 479, 271, 40);

    for (int x = 0; x <= MID; x += 2) {
        nya_at(x, (x / 2) % 2 ? "( o.o )" : "( o.o)~");
        if (wait_frames(2)) goto done;
    }
    static const char name[] = "N y a L a u n c y";
    for (int i = 1; i <= (int)strlen(name); i++) {
        pspDebugScreenSetXY(MID - 4, ROW + 4);
        ui_color(COL_TITLE, COL_BG); printf("%.*s", i, name);
        if (wait_frames(2)) goto done;
    }
    pspDebugScreenSetXY(MID - 3, ROW + 6);
    ui_color(COL_DIM, COL_BG); printf("Compact Launcher for PSP Go");
    nya_at(MID, "( ^.- )");                 // wink
    if (wait_frames(30)) goto done;
    nya_at(MID, "( ^w^ )");
    wait_frames(20);
done:
    fx_clear();
    ui_fx_header();
    ui_color(COL_TEXT, COL_BG);
}
