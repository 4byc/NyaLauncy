// Files: a small file manager and save data manager.
//
// Three tabs (L/R): Internal storage, Memory Stick, and Save Data.
// Files can be copied, moved and deleted; saves can be copied to the other
// storage (a backup) or deleted. Deliberately small: no rename, no new
// folder, no file viewer - the XMB already does those well.
//
// Safety: nothing is ever overwritten; deleting asks twice; the PSP folder
// and its system folders, ARK's folder and NyaLauncy's own folder cannot be
// deleted or moved; nothing is written while USB is on.
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspiofilemgr.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "app.h"
#include "ui.h"
#include "lang.h"
#include "fsutil.h"
#include "work.h"
#include "isoinfo_core.h"

#define printf ui_printf

#define MAX_ENTRIES 256
#define PATH_LEN    256
#define LIST_ROWS   (UI_LIST_ROWS - 2)      // rows 7..26, under the path line

enum { TAB_INT, TAB_MS, TAB_SAVE, TAB_COUNT };

typedef struct {
    char name[128];
    char path[PATH_LEN];
    int  dir;
    long long size;             // -1 = not computed
    char title[64];             // save data: game title
    char detail[64];            // save data: save title
    int  internal;              // save data: on ef0
} Entry;

static Entry entries[MAX_ENTRIES];
static int count;
static int tab = TAB_INT;
static char cwd[PATH_LEN] = "ef0:";

static struct { char path[PATH_LEN]; int cut; } clip;

// ---------- helpers ----------
static int ms_available(void) {
    u32 t, f;
    return !ms0_is_alias() && storage_mb("ms0:", &t, &f) == 0;
}

static const char *base(const char *p) {
    const char *s = strrchr(p, '/');
    return s ? s + 1 : p;
}

static void human(long long n, char *out, int cap) {
    if (n < 0)              out[0] = '\0';
    else if (n < 1024)      snprintf(out, cap, "%d B", (int)n);
    else if (n < 1 << 20)   snprintf(out, cap, "%d KB", (int)(n >> 10));
    else if (n < 1 << 30)   snprintf(out, cap, "%d.%d MB", (int)(n >> 20), (int)((n >> 10) % 1024 * 10 / 1024));
    else                    snprintf(out, cap, "%d.%d GB", (int)(n >> 30), (int)((n >> 20) % 1024 * 10 / 1024));
}

static int ieq_prefix(const char *s, const char *prefix) {
    return !strncasecmp(s, prefix, strlen(prefix));
}

// A protected folder the user unlocked (after a warning). It stays unlocked
// until it is locked again or Files is closed.
static char unlocked[PATH_LEN];

static int under(const char *p, const char *dir) {
    size_t n = strlen(dir);
    return n && !strncasecmp(p, dir, n) && (p[n] == '\0' || p[n] == '/');
}

// Paths that must never be deleted or moved.
static int is_protected(const char *p) {
    const char *s = strchr(p, '/');
    if (!s || !s[1]) return 1;                                // a storage root: always
    if (under(p, unlocked)) return 0;
    s++;
    if (ieq_prefix(s, "PSP") && (s[3] == '\0' || (s[3] == '/' && !strchr(s + 4, '/'))))
        return 1;                                             // PSP and PSP/<system folder>
    const char *ark = strstr(p, "/PSP/SAVEDATA/");
    if (ark && ieq_prefix(ark + 14, "ARK_")) return 1;         // ARK and anything in it
    char self[PATH_LEN];
    snprintf(self, sizeof(self), "%s", app_install_path());
    char *slash = strrchr(self, '/');
    if (slash) {
        *slash = '\0';
        size_t n = strlen(self);
        if (n && !strncasecmp(p, self, n) && (p[n] == '\0' || p[n] == '/')) return 1;   // NyaLauncy
    }
    return 0;
}

static int cmp_entry(const void *a, const void *b) {
    const Entry *x = a, *y = b;
    if (x->dir != y->dir) return y->dir - x->dir;              // folders first
    return strcasecmp(x->title[0] ? x->title : x->name, y->title[0] ? y->title : y->name);
}

// ---------- scanning ----------
static void scan_folder(void) {
    count = 0;
    char open[PATH_LEN];
    snprintf(open, sizeof(open), "%s/", cwd);
    SceUID d = sceIoDopen(open);
    if (d < 0) return;
    SceIoDirent ent;
    memset(&ent, 0, sizeof(ent));
    while (sceIoDread(d, &ent) > 0 && count < MAX_ENTRIES) {
        if (ent.d_name[0] != '.') {
            Entry *e = &entries[count++];
            memset(e, 0, sizeof(*e));
            snprintf(e->name, sizeof(e->name), "%s", ent.d_name);
            snprintf(e->path, sizeof(e->path), "%s/%s", cwd, ent.d_name);
            e->dir = FIO_S_ISDIR(ent.d_stat.st_mode);
            e->size = e->dir ? -1 : ent.d_stat.st_size;
        }
        memset(&ent, 0, sizeof(ent));
    }
    sceIoDclose(d);
    qsort(entries, count, sizeof(Entry), cmp_entry);
}

static void read_save_info(Entry *e) {
    static unsigned char sfo[4096];
    char p[PATH_LEN];
    snprintf(p, sizeof(p), "%s/PARAM.SFO", e->path);
    int n = fs_read(p, sfo, sizeof(sfo));
    if (n <= 0) return;
    if (sfo_get_string(sfo, n, "TITLE", e->title, sizeof(e->title)) == 0) text_ascii(e->title);
    if (sfo_get_string(sfo, n, "SAVEDATA_TITLE", e->detail, sizeof(e->detail)) == 0) text_ascii(e->detail);
}

static void scan_saves_in(const char *dev, int internal) {
    char dir[64];
    snprintf(dir, sizeof(dir), "%s/PSP/SAVEDATA", dev);
    SceUID d = sceIoDopen(dir);
    if (d < 0) return;
    SceIoDirent ent;
    memset(&ent, 0, sizeof(ent));
    while (sceIoDread(d, &ent) > 0 && count < MAX_ENTRIES) {
        if (ent.d_name[0] != '.' && FIO_S_ISDIR(ent.d_stat.st_mode)) {
            Entry *e = &entries[count++];
            memset(e, 0, sizeof(*e));
            snprintf(e->name, sizeof(e->name), "%s", ent.d_name);
            snprintf(e->path, sizeof(e->path), "%s/%s", dir, ent.d_name);
            e->dir = 1;
            e->internal = internal;
            e->size = fs_tree_size(e->path);
            read_save_info(e);
        }
        memset(&ent, 0, sizeof(ent));
    }
    sceIoDclose(d);
}

static void scan_saves(void) {
    count = 0;
    scan_saves_in("ef0:", 1);
    if (ms_available()) scan_saves_in("ms0:", 0);
    qsort(entries, count, sizeof(Entry), cmp_entry);
}

static void rescan(void) {
    ui_header(L("Files", "File"));
    ui_color(COL_DIM, COL_BG);
    printf(L("Reading...\n", "Membaca...\n"));
    if (tab == TAB_SAVE) scan_saves(); else scan_folder();
}

// ---------- operations ----------
static void progress(const char *path) {
    work_file(path);
}

static const char *dev_label(const char *path) {
    return !strncmp(path, "ef0", 3) ? "INT" : "MS";
}

// Progress screen with Nya; rom and 	o are paths (to may be NULL).
static void busy(const char *what, int kind, const char *from, const char *to) {
    work_begin(L("Files", "File"), what, kind, dev_label(from), to ? dev_label(to) : "");
}

static UiNote note_result(int r, const char *ok) {
    static char buf[80];
    if (r == 0) return NOTE(NOTE_OK, ok);
    snprintf(buf, sizeof(buf), L("Failed (code %d). Nothing was overwritten.",
                                 "Gagal (kode %d). Tidak ada yang tertimpa."), r);
    return NOTE(NOTE_ERROR, buf);
}

#define USB_BLOCKS NOTE(NOTE_WARN, L("USB is on: turn it off (hold L+R) before changing files.", \
                                     "USB menyala: matikan (tahan L+R) sebelum mengubah file."))
#define PROTECTED  NOTE(NOTE_WARN, L("This folder is protected and cannot be changed.", \
                                     "Folder ini dilindungi dan tidak bisa diubah."))

static UiNote paste_here(void) {
    if (!clip.path[0]) return NO_NOTE;
    if (usb_is_on()) return USB_BLOCKS;
    char dst[PATH_LEN];
    snprintf(dst, sizeof(dst), "%s/%s", cwd, base(clip.path));
    if (fs_exists(dst)) return NOTE(NOTE_WARN, L("Something with that name is already here.",
                                                 "Sudah ada file dengan nama itu di sini."));
    busy(base(clip.path), WORK_COPY, clip.path, dst);
    int r = clip.cut ? fs_move_tree(clip.path, dst, progress) : fs_copy_tree(clip.path, dst, progress);
    UiNote note = note_result(r, clip.cut ? L("Moved.", "Dipindahkan.") : L("Copied.", "Disalin."));
    if (r == 0 && clip.cut) clip.path[0] = '\0';
    return work_done(note);
}

// Copies a save to the other storage (internal <-> Memory Stick).
static UiNote copy_save(const Entry *e) {
    if (usb_is_on()) return USB_BLOCKS;
    char dst[PATH_LEN];
    snprintf(dst, sizeof(dst), "%s/PSP/SAVEDATA/%s", e->internal ? "ms0:" : "ef0:", e->name);
    if (fs_exists(dst)) return NOTE(NOTE_WARN, L("That save already exists on the other storage.",
                                                 "Save itu sudah ada di penyimpanan lain."));
    char dir[48];
    snprintf(dir, sizeof(dir), "%s/PSP/SAVEDATA", e->internal ? "ms0:" : "ef0:");
    sceIoMkdir(dir, 0777);
    busy(e->title[0] ? e->title : e->name, WORK_COPY, e->path, dst);
    return work_done(note_result(fs_copy_tree(e->path, dst, progress),
                                 e->internal ? L("Copied to the Memory Stick.", "Disalin ke Memory Stick.")
                                             : L("Copied to internal storage.", "Disalin ke memori internal.")));
}

// Asks once more before deleting. Returns 1 if confirmed.
static int confirm_delete(const Entry *e) {
    char size[24];
    human(e->dir ? fs_tree_size(e->path) : e->size, size, sizeof(size));
    ui_header(L("Delete", "Hapus"));
    ui_color(COL_TEXT, COL_BG);
    printf(L(" Delete this %s?\n\n", " Hapus %s ini?\n\n"),
           e->dir ? L("folder and everything in it", "folder beserta isinya") : L("file", "file"));
    ui_color(COL_ACCENT2, COL_BG);
    printf("   %.60s\n", e->title[0] ? e->title : e->name);
    ui_color(COL_DIM, COL_BG);
    printf("   %.60s\n   %s\n", e->path, size);
    ui_note(NOTE(NOTE_WARN, L("This cannot be undone.", "Ini tidak bisa dibatalkan.")));
    ui_footer(L("X delete   O cancel", "X hapus   O batal"));
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & PSP_CTRL_CROSS) return 1;
        if (p & (PSP_CTRL_CIRCLE | PSP_CTRL_TRIANGLE)) return 0;
        sceDisplayWaitVblankStart();
    }
}

static UiNote delete_entry(const Entry *e) {
    if (usb_is_on()) return USB_BLOCKS;
    if (is_protected(e->path)) return PROTECTED;
    if (!confirm_delete(e)) return NO_NOTE;
    busy(e->title[0] ? e->title : e->name, WORK_DELETE, e->path, NULL);
    return work_done(note_result(fs_delete_tree(e->path, progress), L("Deleted.", "Dihapus.")));
}

// Unlocks a protected folder after a clear warning. Returns 1 if confirmed.
static int confirm_unlock(const Entry *e) {
    ui_header(L("Unlock", "Buka kunci"));
    ui_color(COL_TEXT, COL_BG);
    printf(L(" Unlock this protected folder?\n\n", " Buka kunci folder yang dilindungi ini?\n\n"));
    ui_color(COL_ACCENT2, COL_BG);
    printf("   %.60s\n", e->title[0] ? e->title : e->name);
    ui_color(COL_DIM, COL_BG);
    printf("   %.60s\n\n", e->path);
    ui_color(COL_TEXT, COL_BG);
    printf(L(" It can then be moved or deleted. Deleting the ARK folder\n"
             " or NyaLauncy that is in use can stop the PSP from booting\n"
             " into them. It locks again when you leave Files.\n",
             " Folder ini lalu bisa dipindah atau dihapus. Menghapus folder\n"
             " ARK atau NyaLauncy yang sedang dipakai bisa membuat PSP\n"
             " gagal boot ke sana. Terkunci lagi saat keluar dari Files.\n"));
    ui_note(NOTE(NOTE_WARN, L("Only unlock a copy you are sure about.",
                              "Buka kunci hanya untuk salinan yang kamu yakin.")));
    ui_footer(L("X unlock   O cancel", "X buka kunci   O batal"));
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & PSP_CTRL_CROSS) return 1;
        if (p & (PSP_CTRL_CIRCLE | PSP_CTRL_TRIANGLE)) return 0;
        sceDisplayWaitVblankStart();
    }
}

// ---------- actions menu ----------
enum { ACT_COPY, ACT_CUT, ACT_PASTE, ACT_DELETE, ACT_SAVE_COPY, ACT_UNLOCK, ACT_LOCK, ACT_CANCEL };

static int pick_action(const Entry *e) {
    int acts[8], n = 0;
    if (e && under(e->path, unlocked)) acts[n++] = ACT_LOCK;
    else if (e && is_protected(e->path) && strchr(e->path, '/')[1]) acts[n++] = ACT_UNLOCK;
    if (tab == TAB_SAVE) {
        if (e && ms_available()) acts[n++] = ACT_SAVE_COPY;
        if (e) acts[n++] = ACT_DELETE;
    } else {
        if (e) { acts[n++] = ACT_COPY; acts[n++] = ACT_CUT; }
        if (clip.path[0]) acts[n++] = ACT_PASTE;
        if (e) acts[n++] = ACT_DELETE;
    }
    acts[n++] = ACT_CANCEL;

    UiList list = { 0, 0 };
    int dirty = 1;
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) dirty = 1;
        if (p & (PSP_CTRL_CIRCLE | PSP_CTRL_TRIANGLE)) return ACT_CANCEL;
        if (ui_list_input(&list, p, n, 0)) dirty = 1;
        if (p & PSP_CTRL_CROSS) return acts[list.sel];
        if (dirty) {
            dirty = 0;
            ui_header(L("Files", "File"));
            ui_color(COL_DIM, COL_BG);
            printf(" %.64s\n\n", e ? (e->title[0] ? e->title : e->name) : cwd);
            for (int i = 0; i < n; i++) {
                const char *label = "";
                switch (acts[i]) {
                case ACT_COPY:      label = L("Copy", "Salin"); break;
                case ACT_CUT:       label = L("Cut (move)", "Potong (pindah)"); break;
                case ACT_PASTE:     label = clip.cut ? L("Move here", "Pindahkan ke sini") : L("Paste here", "Tempel di sini"); break;
                case ACT_DELETE:    label = L("Delete", "Hapus"); break;
                case ACT_SAVE_COPY: label = e && e->internal ? L("Copy to Memory Stick", "Salin ke Memory Stick")
                                                            : L("Copy to internal storage", "Salin ke memori internal"); break;
                case ACT_UNLOCK:    label = L("Unlock (allow move/delete)", "Buka kunci (boleh pindah/hapus)"); break;
                case ACT_LOCK:      label = L("Lock again", "Kunci lagi"); break;
                case ACT_CANCEL:    label = L("Cancel", "Batal"); break;
                }
                ui_item(i == list.sel, "%s", label);
            }
            if (clip.path[0]) {
                static char c[80];
                snprintf(c, sizeof(c), L("Clipboard: %.50s", "Papan klip: %.48s"), base(clip.path));
                ui_note(NOTE(NOTE_INFO, c));
            }
            ui_footer(L("X select   O cancel", "X pilih   O batal"));
        }
        sceDisplayWaitVblankStart();
    }
}

static UiNote run_action(int act, Entry *e) {
    switch (act) {
    case ACT_COPY:
    case ACT_CUT:
        if (act == ACT_CUT && is_protected(e->path)) return PROTECTED;
        snprintf(clip.path, sizeof(clip.path), "%s", e->path);
        clip.cut = act == ACT_CUT;
        return NOTE(NOTE_INFO, L("Now open the target folder and choose Paste.",
                                 "Buka folder tujuan, lalu pilih Tempel."));
    case ACT_PASTE:     return paste_here();
    case ACT_DELETE:    return delete_entry(e);
    case ACT_SAVE_COPY: return copy_save(e);
    case ACT_UNLOCK:
        if (!confirm_unlock(e)) return NO_NOTE;
        snprintf(unlocked, sizeof(unlocked), "%s", e->path);
        return NOTE(NOTE_WARN, L("Unlocked until you leave Files.", "Terbuka sampai keluar dari Files."));
    case ACT_LOCK:
        unlocked[0] = '\0';
        return NOTE(NOTE_OK, L("Locked again.", "Terkunci lagi."));
    }
    return NO_NOTE;
}

// ---------- screen ----------
static const char *tab_name(int t) {
    switch (t) {
    case TAB_INT: return L("Internal", "Internal");
    case TAB_MS:  return "Memory Stick";
    default:      return L("Save Data", "Save Data");
    }
}

static void set_tab(int t) {
    tab = t;
    if (tab == TAB_INT) snprintf(cwd, sizeof(cwd), "ef0:");
    if (tab == TAB_MS)  snprintf(cwd, sizeof(cwd), "ms0:");
}

static void draw(UiList *list, UiNote note) {
    ui_list_scroll(list, count, LIST_ROWS);
    char title[32];
    snprintf(title, sizeof(title), "%s (%d)", L("Files", "File"), count);
    ui_header(title);

    // Tabs: < L  Internal | Memory Stick | Save Data  R >
    ui_color(COL_DIM, COL_BG); printf("< L  ");
    for (int t = 0; t < TAB_COUNT; t++) {
        if (t == TAB_MS && !ms_available()) continue;
        ui_color(t == tab ? COL_ACCENT2 : COL_DIM, COL_BG);
        printf(t == tab ? "[%s]  " : " %s   ", tab_name(t));
    }
    ui_color(COL_DIM, COL_BG); printf("R >\n");
    if (tab != TAB_SAVE) {
        ui_color(COL_ACCENT2, COL_BG);
        printf(" %.64s/\n", cwd);
    } else {
        printf("\n");
    }
    ui_color(COL_TEXT, COL_BG);

    if (count == 0) {
        printf(tab == TAB_SAVE ? L("No save data found.\n", "Tidak ada save data.\n")
                               : L("This folder is empty.\n", "Folder ini kosong.\n"));
    }
    for (int i = list->top; i < count && i < list->top + LIST_ROWS; i++) {
        Entry *e = &entries[i];
        char size[16];
        human(e->size, size, sizeof(size));
        if (tab == TAB_SAVE)
            ui_item(i == list->sel, "[%s] %-44.44s %9s", e->internal ? "INT" : "MS ",
                    e->title[0] ? e->title : e->name, size);
        else if (e->dir)
            ui_item(i == list->sel, "[DIR] %.56s", e->name);
        else
            ui_item(i == list->sel, "      %-46.46s %9s", e->name, size);
    }

    if (count > 0) {
        Entry *e = &entries[list->sel];
        pspDebugScreenSetXY(1, UI_ROW_DETAIL);
        ui_color(COL_DIM, COL_BG);
        if (tab == TAB_SAVE)
            printf("%-*.*s", UI_TEXT_W, UI_TEXT_W, e->detail[0] ? e->detail : e->name);
        else
            printf("%-*.*s", UI_TEXT_W, UI_TEXT_W, e->path);
        if (note.kind == NOTE_NONE && is_protected(e->path))
            note = NOTE(NOTE_INFO, L("Protected: cannot be deleted or moved.",
                                     "Dilindungi: tidak bisa dihapus atau dipindah."));
    }
    if (note.kind == NOTE_NONE && count >= MAX_ENTRIES)   // the scan stops at the limit
        note = NOTE(NOTE_INFO, L("Folder full: only the first 256 items are shown.",
                                 "Folder penuh: hanya 256 item pertama yang tampil."));
    ui_note(note);
    if (tab == TAB_SAVE)
        ui_footer(L("/\\ actions   L/R tab   O back", "/\\ aksi   L/R tab   O kembali"));
    else
        ui_footer(L("X open   /\\ actions   L/R tab   O up", "X buka   /\\ aksi   L/R tab   O naik"));
}

void files_screen(void) {
    UiList list = { 0, 0 };
    UiNote note = NO_NOTE;
    unlocked[0] = '\0';                // every visit starts locked
    if (tab == TAB_MS && !ms_available()) set_tab(TAB_INT);
    rescan();
    int dirty = 1;

    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) dirty = 1;

        if (p & (PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER)) {      // L+R together is USB (handled by ui)
            int t = tab;
            do t = (p & PSP_CTRL_LTRIGGER) ? (t + TAB_COUNT - 1) % TAB_COUNT : (t + 1) % TAB_COUNT;
            while (t == TAB_MS && !ms_available());
            set_tab(t);
            rescan();
            list.sel = list.top = 0;
            note = NO_NOTE;
            dirty = 1;
        }
        if (p & PSP_CTRL_CIRCLE) {
            char *slash = strrchr(cwd, '/');
            if (tab == TAB_SAVE || !slash) return;                // at the top: leave
            *slash = '\0';                                        // up one folder
            rescan();
            list.sel = list.top = 0;
            note = NO_NOTE;
            dirty = 1;
        }
        if (ui_list_input(&list, p, count, LIST_ROWS)) { note = NO_NOTE; dirty = 1; }
        if (count > 0 && (p & PSP_CTRL_CROSS) && tab != TAB_SAVE && entries[list.sel].dir) {
            snprintf(cwd, sizeof(cwd), "%s", entries[list.sel].path);
            rescan();
            list.sel = list.top = 0;
            note = NO_NOTE;
            dirty = 1;
        }
        if (p & PSP_CTRL_TRIANGLE) {
            Entry *e = count > 0 ? &entries[list.sel] : NULL;
            int act = pick_action(e);
            if (act != ACT_CANCEL) {
                note = run_action(act, e);
                if (act != ACT_COPY && act != ACT_CUT) rescan();
            }
            dirty = 1;
        }

        if (dirty) {
            dirty = 0;
            draw(&list, note);
        }
        sceDisplayWaitVblankStart();
    }
}
