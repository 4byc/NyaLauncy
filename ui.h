#ifndef UI_H
#define UI_H

#include <psptypes.h>

#define NYA_VERSION "v0.44"

// Theme colors (0x00BBGGRR)
#define COL_BG      0x00201018   // deep purple background
#define COL_SEL     0x00702858   // selected row
#define COL_TEXT    0x00F0F0F0
#define COL_DIM     0x00A09090
#define COL_LINE    0x00704860
#define COL_TITLE   0x00FFFFFF
#define COL_ACCENT  0x00B469FF   // pink
#define COL_ACCENT2 0x00FFD060   // light blue
#define COL_GOOD    0x0070E070
#define COL_WARN    0x0040D0FF
#define COL_BAD     0x005050FF

// Extra bit returned by ui_read_pressed() when the screen must be redrawn
// (for example after the global L+R USB toggle).
#define UI_REDRAW 0x80000000u

// Layout tokens. The debug screen is 68 x 34 characters; see docs/UI.md.
#define UI_COLS         68
#define UI_TEXT_W       66   // widest line of text (columns 1..66)
#define UI_ROW_CONTENT  5    // first row under the header
#define UI_LIST_ROWS    22   // list rows from UI_ROW_CONTENT (rows 5..26)
#define UI_ROW_DETAIL   29   // details of the selected item (rows 28-29)
#define UI_ROW_STATUS   30   // ui_note() messages
#define UI_ROW_FOOTER   33   // button legend (divider on row 32)

// Status messages, shown by ui_note() on UI_ROW_STATUS.
enum { NOTE_NONE, NOTE_INFO, NOTE_OK, NOTE_WARN, NOTE_ERROR };
typedef struct { int kind; const char *text; } UiNote;
#define NO_NOTE ((UiNote){ NOTE_NONE, "" })
#define NOTE(kind, text) ((UiNote){ (kind), (text) })

// Cursor and scroll position of a list screen.
typedef struct { int sel, top; } UiList;

// Up/Down move (wrapping), Left/Right jump a page. Returns 1 if it moved.
int  ui_list_input(UiList *l, unsigned int pressed, int count, int page);

// Keeps the selection inside a window of `rows` visible rows.
void ui_list_scroll(UiList *l, int count, int rows);

void ui_init(void);
unsigned int ui_read_pressed(void);
void ui_header(const char *title);
void ui_footer(const char *fmt, ...);
void ui_item(int selected, const char *fmt, ...);
void ui_item_at(int x, int y, int width, int selected, const char *text);
// A 10-step bar. high_is_good: 1 for battery (low = red), 0 for storage
// (full = red).
void ui_bar(int x, int y, const char *label, int pct, const char *suffix, int high_is_good);
// Draws (or clears, for NOTE_NONE) the status message on UI_ROW_STATUS.
void ui_note(UiNote note);
void ui_note_silent(UiNote note);   // same, without the warning sound
void ui_section(const char *name);
void ui_marquee(int x, int y, int width, const char *text, int offset);
void ui_color(u32 fg, u32 bg);
void ui_wait_button(void);

// Today as YYYYMMDD from the PSP clock (0 if it cannot be read), and whether
// that date looks right (see clock_plausible in config.h).
int  ui_today(void);
int  ui_clock_ok(void);

// Screens
void games_screen(void);
void plugin_manager_screen(void);
void sysinfo_screen(void);
void nerd_mode_screen(void);

// ARK's SETTINGS.TXT (arkset.c): game CPU speed in MHz, 0 = ARK default.
// get returns -1 if the file is missing; set returns <0 on failure.
int  arkset_get_clock(void);
int  arkset_set_clock(int mhz);
// "launcher" line: boot into ARK's custom launcher (VBOOT.PBP) instead of the
// XMB. get returns 1/0, or -1 if SETTINGS.TXT is missing.
int  arkset_get_launcher(void);
int  arkset_set_launcher(int on);
const char *arkset_path(void);      // SETTINGS.TXT in use, or NULL
// Per game: the CPU speed for one disc ID, 0 = the global setting, <0 = error.
int  arkset_get_game_clock(const char *id);
int  arkset_set_game_clock(const char *id, int mhz);

// Games (games.c): launch by path, e.g. for auto-start of the last game.
int  games_launch_path(const char *path);
void games_title_of(const char *path, char *out, int cap);

// Counters for the main menu dashboard
void games_count(int *internal, int *ms);
void plugins_count(int *on, int *off);
int  plugins_usb_busy(void);   // 1 if a USB plugin (RemoteJoyLite) is turned on
int  storage_mb(const char *dev, u32 *total_mb, u32 *free_mb);   // <0 on error
int  ms0_is_alias(void);    // 1 if ms0: is just the internal storage redirected

// USB (usb.c)
void usb_screen(void);
int  usb_enable(void);
void usb_disable(void);
int  usb_is_on(void);
int  usb_toggle(void);      // returns <0 on error
int  usb_last_error(void);
int  usb_state_changed(void);
int  usb_linked_seconds(void);   // -1 when the PC link is down
int  usb_take_pc_changes(void);  // 1 once after USB was turned off

#endif
