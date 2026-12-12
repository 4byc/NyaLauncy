// Game page: plugins for one game. ARK loads a PLUGINS.TXT line whose
// runlevel is a disc ID ("ULUS10512, ef0:/SEPLUGINS/cwcheat.prx, on") only
// for that game, so a plugin can be on for some games and off for the rest.
// Only the line of the plugin being changed is rewritten; the previous file
// is kept as PLUGINS.BAK.
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <string.h>
#include <stdio.h>
#include "ui.h"
#include "lang.h"
#include "fsutil.h"
#include "app.h"
#include "plugins_core.h"
#include "games_int.h"

#define printf pspDebugScreenPrintf
#define MAX_PLUGS 24

// The same files and order as the Plugin Manager; the first one found is used.
static const char *candidates[] = {
    "ef0:/SEPLUGINS/PLUGINS.TXT",
    "ms0:/SEPLUGINS/PLUGINS.TXT",
};

static PluginFile file;
static PluginEntry entries[PC_MAX_LINES];
static char buf[PC_MAX_LINES * PC_LINE_LEN];
static const char *path;

static int load(void) {
    int skip_ms0 = ms0_is_alias();
    for (unsigned i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++) {
        if (skip_ms0 && candidates[i][0] == 'm') continue;
        int n = fs_read(candidates[i], buf, sizeof(buf));
        if (n < 0) continue;
        if (pc_load(&file, buf, n) < 0) return -2;      // too long: do not touch
        path = candidates[i];
        return 0;
    }
    return -1;
}

static const char *base(const char *p) {
    const char *s = strrchr(p, '/');
    return s ? s + 1 : p;
}

UiNote game_plugins_screen(const Game *g) {
    if (!g->id[0]) return NOTE(NOTE_INFO, L("This game has no disc ID, so it cannot have its own plugins.",
                                            "Game ini tak punya ID disk, jadi tak bisa punya plugin sendiri."));
    int r = load();
    if (r == -1) return NOTE(NOTE_WARN, L("PLUGINS.TXT not found.", "PLUGINS.TXT tidak ditemukan."));
    if (r < 0)   return NOTE(NOTE_WARN, L("PLUGINS.TXT is too long to edit safely.", "PLUGINS.TXT terlalu panjang untuk diubah dengan aman."));

    // Copy the paths: entries[] is parsed again after every change.
    static char names[MAX_PLUGS][200];
    int n = pc_parse(&file, entries, PC_MAX_LINES);
    const char *found[MAX_PLUGS];
    int count = pc_game_plugins(entries, n, found, MAX_PLUGS);
    if (count == 0) return NOTE(NOTE_INFO, L("No game plugins in PLUGINS.TXT.", "Tidak ada plugin game di PLUGINS.TXT."));
    for (int i = 0; i < count; i++) snprintf(names[i], sizeof(names[i]), "%s", found[i]);

    UiList list = { 0, 0 };
    UiNote note = NO_NOTE;
    int dirty = 1;
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) dirty = 1;
        if (p & PSP_CTRL_CIRCLE) return NO_NOTE;
        if (ui_list_input(&list, p, count, 0)) dirty = 1;
        if (p & PSP_CTRL_CROSS) {
            dirty = 1;
            const char *plug = names[list.sel];
            n = pc_parse(&file, entries, PC_MAX_LINES);
            int i = pc_find(entries, n, g->id, plug);
            int on = !(i >= 0 && entries[i].enabled);
            if (usb_is_on()) { note = USB_ON_NOTE; continue; }
            if (on && pc_on_for_all_games(entries, n, plug)) {
                note = NOTE(NOTE_INFO, L("Already on for every game.", "Sudah menyala untuk semua game."));
                continue;
            }
            if (pc_set(&file, g->id, plug, on) < 0) { note = NOTE(NOTE_ERROR, L("PLUGINS.TXT is full.", "PLUGINS.TXT penuh.")); continue; }
            int len = pc_serialize(&file, buf, sizeof(buf));
            if (len < 0 || fs_write_safe(path, buf, len) < 0) {
                load();                                  // back to what is on the storage
                note = NOTE(NOTE_ERROR, L("Could not save PLUGINS.TXT.", "PLUGINS.TXT gagal disimpan."));
                continue;
            }
            note = NOTE(NOTE_OK, on ? L("On for this game. Used the next time it starts.", "Menyala untuk game ini. Dipakai saat game dimulai lagi.")
                                    : L("Off for this game.", "Mati untuk game ini."));
        }
        if (dirty) {
            dirty = 0;
            n = pc_parse(&file, entries, PC_MAX_LINES);
            ui_header(L("Plugins for this game", "Plugin untuk game ini"));
            ui_color(COL_DIM, COL_BG);
            printf(" %.40s  %s\n\n", g->name, g->id);
            for (int i = 0; i < count && i < UI_LIST_ROWS - 2; i++) {
                int k = pc_find(entries, n, g->id, names[i]);
                const char *state = pc_on_for_all_games(entries, n, names[i]) ? L("all games", "semua game")
                                  : (k >= 0 && entries[k].enabled) ? L("ON", "NYALA") : L("off", "mati");
                ui_item(i == list.sel, "%-36.36s %s", base(names[i]), state);
            }
            ui_note(note);
            ui_footer(L("X on/off for this game   O back", "X nyala/mati untuk game ini   O kembali"));
        }
        sceDisplayWaitVblankStart();
    }
}
