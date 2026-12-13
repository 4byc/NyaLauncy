// NyaLauncy UI: theme colors, ASCII header, footer bar, list items and a
// light animation (blinking cat, live clock and battery).
//
// The debug screen draws straight to the framebuffer, so animation only
// repaints a few small fixed areas instead of the whole screen (no flicker).
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <psppower.h>
#include <psprtc.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "ui.h"
#include "shot.h"
#include "fx.h"
#include "player.h"
#include <malloc.h>
#include "lang.h"
#include "config.h"
#include "sound.h"

#define printf pspDebugScreenPrintf

#define COLS UI_COLS        // characters per row on the debug screen

static const char *current_title = "";
static int auto_frame = 1;          // ui_footer() frames the content area

void ui_no_frame(void) { auto_frame = 0; }

// ---------- colors ----------
void ui_color(u32 fg, u32 bg) {
    pspDebugScreenSetTextColor(fg);
    pspDebugScreenSetBackColor(bg);
}
static void normal(void) { ui_color(COL_TEXT, COL_BG); }

// ---------- animated parts ----------
static int frame = 0;

// Nya's eyes in the header follow the PSP: happy while charging, sleepy
// on a low battery, wide awake while linked to the PC.
static const char *nya_eyes(void) {
    if (usb_is_on()) return "O.O";
    if (scePowerIsBatteryCharging()) return "^.^";
    if (scePowerIsBatteryExist() && scePowerGetBatteryLifePercent() < 15) return "u.u";
    return "o.o";
}

static void draw_eyes(int closed) {
    pspDebugScreenSetXY(2, 1);
    ui_color(COL_ACCENT, COL_BG);
    printf("%s", closed ? "-.-" : nya_eyes());
}

static void draw_status(void) {
    ScePspDateTime t;
    sceRtcGetCurrentClockLocalTime(&t);
    int bat = scePowerIsBatteryExist() ? scePowerGetBatteryLifePercent() : -1;
    int charging = scePowerIsBatteryCharging();

    pspDebugScreenSetXY(COLS - 16, 0);
    ui_color(COL_DIM, COL_BG);
    printf("%02d:%02d ", t.hour, t.minute);
    if (bat < 0) { printf("  AC   "); return; }
    u32 col = charging ? COL_GOOD : bat <= 15 ? COL_BAD : bat <= 35 ? COL_WARN : COL_GOOD;
    printf("    ");                                  // room for the drawn battery

    // Battery drawn in pixels: outline, nub, and 4 bars. While charging the
    // bars fill up in a loop, like a phone.
    int x = (COLS - 10) * UI_CELL_W, y = 1;
    ui_px_rect(x, y, 22, 1, COL_DIM);   ui_px_rect(x, y + 6, 22, 1, COL_DIM);
    ui_px_rect(x, y, 1, 7, COL_DIM);    ui_px_rect(x + 21, y, 1, 7, COL_DIM);
    ui_px_rect(x + 22, y + 2, 2, 3, COL_DIM);
    int bars = (bat + 24) / 25;                      // 1..4 for 1..100 %
    if (charging) bars = (frame / 60) % 5;
    for (int i = 0; i < 4; i++)
        ui_px_rect(x + 2 + i * 5, y + 2, 4, 3, i < bars ? col : COL_BG);

    pspDebugScreenSetXY(COLS - 6, 0);
    ui_color(col, COL_BG);
    printf("%3d%% ", bat);
}

static void draw_usb_tag(void) {
    pspDebugScreenSetXY(COLS - 16, 1);
    if (usb_last_error() < 0) { ui_color(COL_BG, COL_BAD);  printf(" USB ERROR "); }
    else if (usb_is_on()) {
        // Linked to the PC: show for how long, so it is visible on every screen.
        int s = usb_linked_seconds();
        ui_color(COL_BG, COL_GOOD);
        if (s < 0)          printf("  USB ON   ");
        else if (s < 6000)  printf(" USB %02d:%02d ", s / 60, s % 60);
        else                printf(" USB %02dh%02d ", s / 3600 % 100, s / 60 % 60);
    }
    else                      { ui_color(COL_BG, COL_BG);   printf("           "); }
}

// ---------- animations ----------
// All run a little every frame from tick(), so nothing waits for them.
// Reduce motion (g_motion) turns them off.
static struct { int x, y, w, step; } sel_anim = { 0, 0, 0, 99 };   // underline under the cursor row
static struct { const char *text; u32 col; int shown, len; } note_anim;
static int opening;                     // a new screen: frames draw themselves open

static void anim_step(void) {
    if (g_motion) return;
    if (sel_anim.step < 8) {            // the cursor underline sweeps across
        sel_anim.step++;
        ui_px_rect(sel_anim.x, sel_anim.y, sel_anim.w * sel_anim.step / 8, 1, COL_ACCENT);
    }
    if (note_anim.text && note_anim.shown < note_anim.len) {   // notes type themselves
        int n = note_anim.shown + 3;
        if (n > note_anim.len) n = note_anim.len;
        pspDebugScreenSetXY(1 + note_anim.shown, UI_ROW_STATUS);
        ui_color(note_anim.col, COL_BG);
        printf("%.*s", n - note_anim.shown, note_anim.text + note_anim.shown);
        note_anim.shown = n;
    }
    int ear = frame % 420;              // Nya flicks an ear now and then
    if (ear == 0 || ear == 12) {
        pspDebugScreenSetXY(0, 0);
        ui_color(COL_ACCENT, COL_BG);
        printf(ear == 0 ? " /\\_/>" : " /\\_/\\");
    }
}

// The playing song, on the right of header row 1 (left of the USB tag).
static void draw_music_tag(void) {
    static int shown;
    int w = usb_is_on() ? 20 : 37;
    int cur = player_current();
    if (cur < 0 && !shown) return;
    pspDebugScreenSetXY(COLS - 1 - w - (usb_is_on() ? 16 : 0), 1);
    if (cur < 0) { ui_color(COL_DIM, COL_BG); printf("%*s", w, ""); shown = 0; return; }
    char title[48], buf[48];
    if (player_meta()->title[0]) snprintf(title, sizeof(title), "%s", player_meta()->title);
    else player_title(cur, title, sizeof(title));
    snprintf(buf, sizeof(buf), "%s %s", player_paused() ? "||" : "~", title);
    ui_color(COL_DIM, COL_BG);
    printf("%*.*s", w, w, buf);
    shown = 1;
}

// Called every frame from ui_read_pressed(). Repaints only small areas.
// Theme effect around Nya in the header (fx.c).
void ui_fx_header(void) { fx_area(0, 0, 63, 23, 7); }

static void tick(void) {
    frame++;
    static int fx_ready;
    if (!fx_ready) { ui_fx_header(); fx_ready = 1; }
    if (frame % 2 == 0) fx_step();
    opening = 0;
    int x = pspDebugScreenGetX(), y = pspDebugScreenGetY();
    anim_step();
    int blink = frame % 240;                     // blink every ~4 s
    if (blink == 0)  draw_eyes(1);
    if (blink == 8)  draw_eyes(0);
    if (frame % 60 == 0) {                       // clock, battery, USB timer every ~1 s
        draw_status();
        if (usb_is_on()) draw_usb_tag();
        draw_music_tag();
        if (blink > 8) draw_eyes(0);              // mood may have changed
    }
    pspDebugScreenSetXY(x, y);
    normal();
}

// ---------- input ----------
#define USB_COMBO (PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER)
#define SHOT_KEYS (PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER | PSP_CTRL_SELECT)
#define USB_HOLD_FRAMES 60      // about one second, same as SELECT for Nerd Mode
static unsigned int prev_buttons = 0;

// Returns the buttons pressed since the last call. Also handles the global
// L+R USB toggle, runs the animation, and reports UI_REDRAW when the screen
// must be redrawn.
// Developer tools: RAM and the songs kept for USB, on the divider above the
// footer, refreshed twice a second.
static int dbg_overlay;
int  ui_debug_overlay(void) { return dbg_overlay; }
void ui_set_debug_overlay(int on) { dbg_overlay = on; }

static void debug_overlay_tick(void) {
    static int n;
    if (!dbg_overlay || ++n % 30) return;
    struct mallinfo mi = mallinfo();
    int x = pspDebugScreenGetX(), y = pspDebugScreenGetY();
    pspDebugScreenSetXY(UI_COLS - 34, UI_ROW_FOOTER - 1);
    ui_color(COL_WARN, COL_BG);
    printf(" heap %5uK sys %5uK usb %d ",
           (unsigned)(mi.uordblks >> 10), (unsigned)(sceKernelMaxFreeMemSize() >> 10), player_cached());
    normal();
    pspDebugScreenSetXY(x, y);
}

unsigned int ui_read_pressed(void) {
    debug_overlay_tick();
    SceCtrlData pad;
    // Started from the XMB, something (a plugin such as leda.prx, or the
    // system) can switch the stick back to digital-only after our start.
    // Checked about once a second and turned on again.
    static int mode_check = 0;
    if (--mode_check <= 0) {
        mode_check = 60;
        int m = 0;
        if (sceCtrlGetSamplingMode(&m) < 0 || m != PSP_CTRL_MODE_ANALOG)
            sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    }
    sceCtrlReadBufferPositive(&pad, 1);
    unsigned int pressed = pad.Buttons & ~prev_buttons;
    prev_buttons = pad.Buttons;
    unsigned int fresh = pressed;

    // USB toggles after L+R alone are held for about a second (like SELECT
    // for Nerd Mode). A quick L+R press does nothing, so plugin combos such as
    // PRXshot's L+R+START do not switch USB on, even when the plugin hides
    // START from us. Another button held with L+R cancels it. While L+R are
    // held, other presses are swallowed, so START does not open the Power menu.
    // A plugin can also hide its whole combo button (PRXshot's SELECT), so a
    // pause of the launcher while L+R are held also cancels it: that pause
    // is the plugin saving a screenshot, and switching USB on in the middle
    // of that write can hang the PSP.
    static int combo_frames = 0, combo_done = 0;
    static SceInt64 last_us = 0;
    SceInt64 now_us = sceKernelGetSystemTimeWide();
    int stalled = last_us && now_us - last_us > 150000;    // more than ~9 frames
    last_us = now_us;
    if ((pad.Buttons & USB_COMBO) == USB_COMBO) {
        if ((pad.Buttons & 0xFFFF & ~USB_COMBO) || stalled) combo_done = 1;
        if (!combo_done && ++combo_frames >= USB_HOLD_FRAMES) {
            combo_done = 1;
            usb_toggle();
            sound_play(SND_OK);
            pressed = UI_REDRAW;
        } else {
            pressed = 0;
            // A bar fills while L+R are held (from a short moment on, so a
            // quick L+R shows nothing). Under the clock, top right.
            if (!combo_done && combo_frames > 8) {
                int w = 96 * combo_frames / USB_HOLD_FRAMES;
                ui_px_rect(374, 17, 100, 6, COL_BG);
                ui_px_rect(374, 17, 100, 1, COL_LINE); ui_px_rect(374, 22, 100, 1, COL_LINE);
                ui_px_rect(374, 17, 1, 6, COL_LINE);   ui_px_rect(473, 17, 1, 6, COL_LINE);
                ui_px_rect(376, 19, w, 2, usb_is_on() ? COL_WARN : COL_GOOD);
            }
        }
    } else {
        if (combo_frames > 8 && !combo_done) pressed |= UI_REDRAW;   // let go early: remove the bar
        if (combo_frames || combo_done) pressed &= ~USB_COMBO;
        combo_frames = combo_done = 0;
    }

    // Screenshot: L+R+SELECT, the same keys as PRXshot in games (PRXshot is
    // only loaded for games). The L+R USB hold is cancelled by the extra key.
    // Checked on the raw presses: the L+R hold above swallows them.
    if ((fresh & SHOT_KEYS) && (pad.Buttons & SHOT_KEYS) == SHOT_KEYS) {
        char name[20];
        if (usb_is_on())
            ui_note(NOTE(NOTE_WARN, L("Screenshot: turn USB off first.", "Screenshot: matikan USB dulu.")));
        else if (shot_save(name, sizeof(name)) == 0) {
            static char msg[64];
            snprintf(msg, sizeof(msg), L("Screenshot saved: %s", "Screenshot tersimpan: %s"), name);
            sound_play(SND_OK);
            ui_note(NOTE(NOTE_OK, msg));
        } else
            ui_note(NOTE(NOTE_ERROR, L("Screenshot failed.", "Screenshot gagal.")));
        pressed &= ~SHOT_KEYS;
    }

    // The analog stick moves like the D-pad: one step on a push, then
    // repeated steps, faster the further it is pushed (lists scroll quickly
    // at full tilt). The stronger axis wins; the middle is a dead zone.
    static int stick_dir = 0, stick_wait = 0;
    int dx = (int)pad.Lx - 128, dy = (int)pad.Ly - 128;
    int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    int tilt = ax > ay ? ax : ay, dir = 0;
    if (tilt > 50)
        dir = ax > ay ? (dx > 0 ? PSP_CTRL_RIGHT : PSP_CTRL_LEFT)
                      : (dy > 0 ? PSP_CTRL_DOWN : PSP_CTRL_UP);
    if (!dir || (pad.Buttons & USB_COMBO) == USB_COMBO) {
        stick_dir = 0;
    } else if (dir != stick_dir) {
        stick_dir = dir;
        stick_wait = 18;                                    // pause before repeating
        pressed |= dir;
    } else if (--stick_wait <= 0) {
        stick_wait = 2 + (127 - (tilt > 127 ? 127 : tilt)) / 8;   // ~2..11 frames
        pressed |= dir;
    }

    // Confirm and back sounds for every screen. A sound from ui_note() or a
    // cursor move later in the same frame replaces these.
    if (pressed & PSP_CTRL_CROSS)       sound_play(SND_OK);
    else if (pressed & PSP_CTRL_CIRCLE) sound_play(SND_BACK);

    // Nerd Mode opens when SELECT (alone) is held for about a second, or by
    // itself after the idle time chosen in Settings (idle_frames(), 0 = never).
    static int select_frames = 0, idle_count = 0;
    static int in_nerd = 0;
    int open_nerd = 0;
    if ((pad.Buttons & 0xFFFF) == PSP_CTRL_SELECT) {
        if (++select_frames >= 60) open_nerd = 1;
    } else {
        select_frames = 0;
    }
    int idle_limit = idle_frames();
    if ((pad.Buttons & 0xFFFF) || stick_dir || idle_limit == 0) idle_count = 0;
    else if (++idle_count >= idle_limit) open_nerd = 1;

    if (open_nerd && !in_nerd) {
        select_frames = idle_count = 0;
        in_nerd = 1;
        nerd_mode_screen();
        in_nerd = 0;
        prev_buttons = 0;
        return UI_REDRAW;
    }
    if (usb_state_changed()) pressed |= UI_REDRAW;
    tick();
    return pressed;
}

int ui_list_input(UiList *l, unsigned int p, int count, int page) {
    if (count <= 0) { l->sel = l->top = 0; return 0; }
    int old = l->sel;
    if (p & PSP_CTRL_UP)    l->sel = (l->sel + count - 1) % count;
    if (p & PSP_CTRL_DOWN)  l->sel = (l->sel + 1) % count;
    if (page > 0 && (p & PSP_CTRL_LEFT))  l->sel = l->sel > page ? l->sel - page : 0;
    if (page > 0 && (p & PSP_CTRL_RIGHT)) l->sel = l->sel + page < count ? l->sel + page : count - 1;
    if (l->sel != old) sound_play(SND_MOVE);
    return l->sel != old;
}

void ui_list_scroll(UiList *l, int count, int rows) {
    if (l->sel >= count) l->sel = count > 0 ? count - 1 : 0;
    if (l->sel < 0) l->sel = 0;
    if (l->sel < l->top) l->top = l->sel;
    if (l->sel >= l->top + rows) l->top = l->sel - rows + 1;
    if (l->top < 0) l->top = 0;
}

int ui_today(void) {
    ScePspDateTime t;
    if (sceRtcGetCurrentClockLocalTime(&t) < 0) return 0;
    return t.year * 10000 + t.month * 100 + t.day;
}

int ui_clock_ok(void) {
    return clock_plausible(ui_today(), g_last_seen);
}

void ui_wait_button(void) {
    ui_footer(L("Press any button...", "Tekan tombol apa saja..."));
    ui_read_pressed();
    while (!(ui_read_pressed() & ~UI_REDRAW)) sceDisplayWaitVblankStart();
}

// ---------- layout ----------
void ui_init(void) {
    pspDebugScreenInit();
    // By default the debug screen wipes a whole row whenever the cursor moves
    // to it (newline or wrapping past the last column), which erased parts of
    // the header and the mascot. All drawing here is positioned explicitly.
    pspDebugScreenClearLineDisable();
    normal();
    pspDebugScreenClear();
}

//   /\_/\   N y a L a u n c y                          12:41  87%
//  ( o.o )  Compact Launcher for PSP Go     v0.7       USB ON
//   > ^ <   >> Title
//  ------------------------------------------------------------------
void ui_header(const char *title) {
    if (title != current_title) opening = 1;     // a new screen: frames open up
    current_title = title;
    auto_frame = 1;
    normal();
    pspDebugScreenClear();

    pspDebugScreenSetXY(0, 0);
    ui_color(COL_ACCENT, COL_BG); printf(" /\\_/\\   ");
    ui_color(COL_DIM, COL_BG);    printf("NyaLauncy");

    // The screen title sits big next to Nya's face; the app name stays small
    pspDebugScreenSetXY(0, 1);
    ui_color(COL_ACCENT, COL_BG); printf("( %s )  ", nya_eyes());
    if (title && title[0]) { ui_color(COL_TITLE, COL_BG); printf("%.40s", title); }

    pspDebugScreenSetXY(0, 2);
    ui_color(COL_ACCENT, COL_BG); printf(" > ^ <   ");

    pspDebugScreenSetXY(0, 3);
    ui_color(COL_LINE, COL_BG);
    for (int i = 0; i < COLS - 1; i++) printf("-");

    draw_status();
    draw_usb_tag();
    draw_music_tag();
    if (g_dev) {                                 // Developer Mode reminder
        pspDebugScreenSetXY(COLS - 16, 2);
        ui_color(COL_BG, COL_WARN); printf("    DEV    ");
    }

    pspDebugScreenSetXY(0, UI_ROW_CONTENT);
    normal();
}

// Buzz once when a warning or error first appears; redraws of the same note
// stay quiet. ui_note_silent() is for status lines that stay on screen.
static const char *last_alert = NULL;

void ui_note_silent(UiNote note) {
    last_alert = note.text;
    ui_note(note);
}

void ui_note(UiNote note) {
    const u32 colors[] = { COL_TEXT, COL_DIM, COL_GOOD, COL_WARN, COL_BAD };
    if (note.kind == NOTE_WARN || note.kind == NOTE_ERROR) {
        if (note.text != last_alert) sound_play(SND_ERROR);
        last_alert = note.text;
    } else {
        last_alert = NULL;
    }
    const char *text = note.kind == NOTE_NONE || !note.text ? "" : note.text;
    u32 col = colors[note.kind >= 0 && note.kind <= NOTE_ERROR ? note.kind : 0];
    pspDebugScreenSetXY(1, UI_ROW_STATUS);
    ui_color(col, COL_BG);
    if (!g_motion && text[0] && text != note_anim.text) {      // a new note types itself in
        printf("%-*s", UI_TEXT_W, "");
        note_anim.text = text; note_anim.col = col; note_anim.shown = 0;
        note_anim.len = (int)strlen(text) < UI_TEXT_W ? (int)strlen(text) : UI_TEXT_W;
    } else {
        if (text == note_anim.text && note_anim.shown < note_anim.len)
            printf("%.*s", note_anim.shown, text);           // redrawn while still typing
        else
            printf("%-*.*s", UI_TEXT_W, UI_TEXT_W, text);
        if (!text[0]) note_anim.text = NULL;
    }
    normal();
}

void ui_footer(const char *fmt, ...) {
    char buf[COLS + 1];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    pspDebugScreenSetXY(0, UI_ROW_FOOTER - 1);
    ui_color(COL_LINE, COL_BG);
    for (int i = 0; i < COLS - 1; i++) printf("-");
    pspDebugScreenSetXY(0, UI_ROW_FOOTER);
    // "X play   O back": groups are split by 3 spaces; in each group the
    // first word is the button (accent color) and the rest its action (dim).
    // Stop one column short of the edge so the cursor never wraps to row 0.
    int col = 1, key = 1;
    printf(" ");
    for (const char *p = buf; *p && col < COLS - 1; p++, col++) {
        if (p[0] == ' ' && p[1] == ' ' && p[2] == ' ') key = 1;
        else if (*p == ' ' && key && p > buf && p[-1] != ' ') key = 0;
        ui_color(*p != ' ' && key ? COL_ACCENT2 : COL_DIM, COL_BG);
        printf("%c", *p);
    }
    ui_color(COL_DIM, COL_BG);
    while (col++ < COLS - 1) printf(" ");
    normal();
    // Every screen sits in one frame, unless it draws its own panels
    if (auto_frame) ui_frame(0, UI_ROW_CONTENT - 1, COLS - 1, UI_ROW_STATUS + 1, NULL);
}

// Draws one list row of `width` columns (including the 3-column cursor).
static void item_row(int selected, int width, const char *buf) {
    int w = width - 3;
    if (selected) {
        // A solid bar with a drawn triangle; the rest of the list is dimmer
        int x = pspDebugScreenGetX(), y = pspDebugScreenGetY();
        ui_color(COL_TITLE, COL_SEL); printf("   %-*.*s", w, w, buf);
        ui_px_arrow(x + 1, y, COL_ACCENT);
        sel_anim.x = x * UI_CELL_W; sel_anim.y = y * UI_CELL_H + 7;     // underline sweeps in
        sel_anim.w = width * UI_CELL_W; sel_anim.step = g_motion ? 99 : 0;
    } else {
        ui_color(COL_TEXT, COL_BG);    printf("   %-*.*s", w, w, buf);
    }
    normal();
}

void ui_item(int selected, const char *fmt, ...) {
    char buf[COLS + 1];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    pspDebugScreenSetXY(1, pspDebugScreenGetY());     // inside the screen frame
    item_row(selected, COLS - 3, buf);
    printf("\n");
}

void ui_item_at(int x, int y, int width, int selected, const char *text) {
    pspDebugScreenSetXY(x, y);
    item_row(selected, width, text);
}

void ui_bar(int x, int y, const char *label, int pct, const char *suffix, int high_is_good) {
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    int filled = (pct + 5) / 10;
    int bad = high_is_good ? pct <= 15 : pct >= 90;
    int warn = high_is_good ? pct <= 35 : pct >= 70;
    pspDebugScreenSetXY(x, y);
    ui_color(COL_TEXT, COL_BG);   printf("%-9s", label);
    ui_color(COL_LINE, COL_BG);   printf("[");
    ui_color(bad ? COL_BAD : warn ? COL_WARN : COL_GOOD, COL_BG);
    for (int i = 0; i < 10; i++) printf(i < filled ? "#" : " ");
    ui_color(COL_LINE, COL_BG);   printf("]");
    ui_color(COL_DIM, COL_BG);    printf(" %3d%% %s", pct, suffix ? suffix : "");
    normal();
}

// Prints `text` in a `width`-column window at (x, y). Text that fits is
// printed as-is; longer text scrolls like a news ticker, `offset` characters
// in, wrapping around with a small gap. Uses the current colors.
void ui_marquee(int x, int y, int width, const char *text, int offset) {
    char out[COLS + 1];
    int len = (int)strlen(text);
    if (width > COLS) width = COLS;
    if (len <= width) {
        snprintf(out, sizeof(out), "%-*s", width, text);
    } else {
        const int gap = 3;
        int span = len + gap;
        for (int i = 0; i < width; i++) {
            int k = (offset + i) % span;
            out[i] = k < len ? text[k] : ' ';
        }
        out[width] = '\0';
    }
    pspDebugScreenSetXY(x, y);
    printf("%s", out);
}

// A section title with a rule after it:  -- Saves -------------------
void ui_section(const char *name) {
    int x = pspDebugScreenGetX();
    ui_color(COL_LINE, COL_BG);   printf("-- ");
    ui_color(COL_ACCENT2, COL_BG); printf("%s ", name);
    int used = x + 3 + (int)strlen(name) + 1;
    ui_color(COL_LINE, COL_BG);
    for (int i = used; i < COLS - 2; i++) printf("-");
    printf("\n");
    normal();
}

// Classic is the original purple and pink. The names are shown as they are
// in both languages.
const UiTheme ui_themes[THEME_COUNT] = {
    //  name        bg          sel         text        dim         line        title       accent      accent2     good        warn        bad
    { "Classic",  0x00201018, 0x00702858, 0x00F0F0F0, 0x00A09090, 0x00704860, 0x00FFFFFF, 0x00B469FF, 0x00FFD060, 0x0070E070, 0x0040D0FF, 0x005050FF },
    { "Midnight", 0x00301A0A, 0x00704020, 0x00F0F0F0, 0x00A09080, 0x00604020, 0x00FFFFFF, 0x00FFC040, 0x0060E0FF, 0x0070E070, 0x0040D0FF, 0x005050FF },
    { "Sakura",   0x00281830, 0x00704090, 0x00F8F0F8, 0x00B0A0B0, 0x00705080, 0x00FFFFFF, 0x00D0A0FF, 0x00F0E0FF, 0x0090E0A0, 0x0060D0FF, 0x006060FF },
    { "Matrix",   0x00000800, 0x00004000, 0x0080FF80, 0x00309030, 0x00205020, 0x00C0FFC0, 0x0040FF40, 0x00FFFF60, 0x0040FF40, 0x0040FFFF, 0x004040FF },
};

// ---------- pixel frames ----------
// The debug font is ASCII only, so frames are drawn as thin lines straight
// into the frame buffer. A character cell is UI_CELL_W x UI_CELL_H pixels.
static u32 *vram_px(int *stride) {
    void *top; int fmt;
    sceDisplayGetFrameBuf(&top, stride, &fmt, PSP_DISPLAY_SETBUF_IMMEDIATE);
    if (!top || fmt != PSP_DISPLAY_PIXEL_FORMAT_8888) return NULL;
    return (u32 *)((u32)top | 0x40000000);
}

void ui_px_rect(int x, int y, int w, int h, u32 color) {
    int stride;
    u32 *v = vram_px(&stride);
    if (!v) return;
    for (int j = y; j < y + h; j++) {
        if (j < 0 || j >= 272) continue;
        for (int i = x; i < x + w; i++)
            if (i >= 0 && i < 480) v[j * stride + i] = 0xFF000000 | color;
    }
}

void ui_frame(int c0, int r0, int c1, int r1, const char *title) {
    // The line runs through the middle of the border cells
    int x0 = c0 * UI_CELL_W + UI_CELL_W / 2, x1 = c1 * UI_CELL_W + UI_CELL_W / 2;
    int y0 = r0 * UI_CELL_H + UI_CELL_H / 2, y1 = r1 * UI_CELL_H + UI_CELL_H / 2;
    if (x1 > 478) x1 = 478;
    u32 c = COL_LINE;
    if (opening && !g_motion) {                         // on a new screen the frame grows open
        int cx = (x0 + x1) / 2, cy = (y0 + y1) / 2;
        for (int s = 1; s <= 4; s++) {
            int hw = (x1 - x0) * s / 8, hh = (y1 - y0) * s / 8;
            ui_px_rect(cx - hw, y0, 2 * hw, 1, c); ui_px_rect(cx - hw, y1, 2 * hw, 1, c);
            ui_px_rect(x0, cy - hh, 1, 2 * hh, c); ui_px_rect(x1, cy - hh, 1, 2 * hh, c);
            sceDisplayWaitVblankStart();
        }
    }
    ui_px_rect(x0 + 2, y0, x1 - x0 - 3, 1, c);          // top, bottom (rounded corners)
    ui_px_rect(x0 + 2, y1, x1 - x0 - 3, 1, c);
    ui_px_rect(x0, y0 + 2, 1, y1 - y0 - 3, c);          // left, right
    ui_px_rect(x1, y0 + 2, 1, y1 - y0 - 3, c);
    ui_px_rect(x0 + 1, y0 + 1, 1, 1, c); ui_px_rect(x1 - 1, y0 + 1, 1, 1, c);
    ui_px_rect(x0 + 1, y1 - 1, 1, 1, c); ui_px_rect(x1 - 1, y1 - 1, 1, 1, c);
    if (title && title[0]) {
        int room = c1 - c0 - 4;
        pspDebugScreenSetXY(c0 + 2, r0);
        ui_color(COL_ACCENT2, COL_BG);
        printf(" %.*s ", room > 0 ? room : 0, title);
        normal();
    }
}

// A small filled triangle pointing right, centred in cell (col, row).
void ui_px_arrow(int col, int row, u32 color) {
    int x = col * UI_CELL_W + 1, y = row * UI_CELL_H;
    for (int i = 0; i < 4; i++) ui_px_rect(x + i, y + i, 1, 7 - 2 * i, color);
}

// Tabs on the header's third row: [ Current 12 ]  Next  Next ...
void ui_tabs(const char *const *names, int count, int sel, int n_sel) {
    pspDebugScreenSetXY(9, 2);
    int col = 9, limit = UI_COLS - 2;
    for (int k = 0; k < count && col < limit; k++) {
        int i = (sel + k) % count;               // the current tab first, then the next ones
        char buf[40];
        if (k == 0) snprintf(buf, sizeof(buf), " %s %d ", names[i], n_sel);
        else        snprintf(buf, sizeof(buf), "  %s", names[i]);
        int len = strlen(buf);
        if (col + len > limit) break;
        if (k == 0) ui_color(COL_TITLE, COL_SEL); else ui_color(COL_DIM, COL_BG);
        printf("%s", buf);
        col += len;
    }
    normal();
}

// printf for screens: inside the screen frame, text that would start in
// column 0 (after a newline) starts in column 1, so the frame line never
// runs through the first letter.
int ui_printf(const char *fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    char *s = buf;
    while (*s) {
        char *nl = strchr(s, '\n');
        if (auto_frame && pspDebugScreenGetX() == 0 && *s != '\n')
            pspDebugScreenSetXY(1, pspDebugScreenGetY());
        if (!nl) { pspDebugScreenPrintf("%s", s); break; }
        *nl = '\0';
        pspDebugScreenPrintf("%s\n", s);
        s = nl + 1;
    }
    return n;
}

// Doubles a block of the screen in place: the w x h pixels at (x, y) become
// 2w x 2h pixels starting at the same corner. Used to draw big ASCII art:
// print it small, then scale it. Works backwards, so no pixel is
// overwritten before it is read.
void ui_px_scale2(int x, int y, int w, int h) {
    int stride;
    u32 *v = vram_px(&stride);
    if (!v) return;
    for (int j = h - 1; j >= 0; j--)
        for (int i = w - 1; i >= 0; i--) {
            u32 c = v[(y + j) * stride + x + i];
            int dx = x + 2 * i, dy = y + 2 * j;
            if (dx + 1 >= 480 || dy + 1 >= 272) continue;
            v[dy * stride + dx] = v[dy * stride + dx + 1] = c;
            v[(dy + 1) * stride + dx] = v[(dy + 1) * stride + dx + 1] = c;
        }
}

// The frame buffer (uncached, 8888) for drawing many pixels at once.
u32 *ui_vram(int *stride) { return vram_px(stride); }
