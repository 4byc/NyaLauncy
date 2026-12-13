// USB Connection: USB mass storage mode straight from the launcher.
// Adapted from ARK-4 extras/menus/arkMenu/src/usb.cpp
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspusb.h>
#include <pspusbstor.h>
#include <kubridge.h>
#include <stdio.h>
#include "ui.h"
#include "player.h"
#include "lang.h"
#include "config.h"

#define printf ui_printf
#define PSP_USBSTOR_EF_DRIVERNAME "USBStorEFlash_Driver"   // PSP Go internal storage
#define USB_PID 0x1c8

static int modules_loaded = 0;
static int usb_on = 0;

static int load_modules(void) {
    static const char *mods[] = {
        "flash0:/kd/semawm.prx",
        "flash0:/kd/usbstor.prx",
        "flash0:/kd/usbstormgr.prx",
        "flash0:/kd/usbstorms.prx",
        "flash0:/kd/usbstoreflash.prx",
        "flash0:/kd/usbstorboot.prx",
    };
    if (modules_loaded) return 0;
    for (unsigned i = 0; i < sizeof(mods) / sizeof(mods[0]); i++) {
        SceUID mid = kuKernelLoadModule(mods[i], 0, NULL);
        // 0x80020139 = module already loaded; that is fine
        if (mid < 0 && mid != (SceUID)0x80020139) return mid;
        if (mid >= 0) sceKernelStartModule(mid, 0, NULL, NULL, NULL);
    }
    modules_loaded = 1;
    return 0;
}

static int last_err = 0;
static int pc_touched = 0;          // USB was on: storage may have changed

int usb_take_pc_changes(void) { int t = pc_touched; pc_touched = 0; return t; }

int usb_is_on(void)      { return usb_on; }
int usb_last_error(void) { return last_err; }

int usb_enable(void) {
    if (usb_on) return 0;
    // The PC takes the storage. A song held in memory plays on; one read
    // from the storage has to stop.
    if (!player_in_memory()) player_stop();
    else if (player_active()) {     // the next songs too, while we still can
        ui_note_silent(NOTE(NOTE_INFO, L("Getting music ready for USB...", "Menyiapkan musik untuk USB...")));
        player_prefetch();
    }
    player_storage_busy(1);
    int r = load_modules();
    if (r < 0) { last_err = r; return r; }
    sceUsbStart(PSP_USBBUS_DRIVERNAME, 0, 0);
    sceUsbStart(PSP_USBSTOR_DRIVERNAME, 0, 0);
    sceUsbStart(PSP_USBSTOR_EF_DRIVERNAME, 0, 0);
    r = sceUsbActivate(USB_PID);
    usb_on = 1;
    if (r < 0) {            // e.g. another plugin owns USB: undo, keep the code
        usb_disable();
        last_err = r;
        return r;
    }
    last_err = 0;
    return r;
}

void usb_disable(void) {
    if (!usb_on) return;
    player_storage_busy(0);
    pc_touched = 1;                 // the PC may have changed files
    sceUsbDeactivate(USB_PID);
    sceUsbStop(PSP_USBSTOR_EF_DRIVERNAME, 0, 0);
    sceUsbStop(PSP_USBSTOR_DRIVERNAME, 0, 0);
    sceUsbStop(PSP_USBBUS_DRIVERNAME, 0, 0);
    usb_on = 0;
    last_err = 0;
    if (cfg_pending) cfg_save();        // settings changed while the PC had the storage
}

int usb_toggle(void) {
    if (usb_on) { usb_disable(); return 0; }
    return usb_enable();
}

// Called by ui_read_pressed() every frame so the screen updates when the
// cable or PC link state changes while USB is on.
// It also remembers when the PC link came up, so the timer keeps counting
// while you move between screens.
static int last_state = -1;
static unsigned long long linked_since = 0;     // 0 = not linked
int usb_state_changed(void) {
    int state = usb_on ? sceUsbGetState() : 0;
    if (state == last_state) return 0;
    if (!(state & PSP_USB_CONNECTION_ESTABLISHED)) linked_since = 0;
    else if (!linked_since) linked_since = sceKernelGetSystemTimeWide();
    last_state = state;
    return 1;
}

int usb_linked_seconds(void) {
    if (!linked_since) return -1;
    return (int)((sceKernelGetSystemTimeWide() - linked_since) / 1000000);
}

// Nya at the bottom of the screen shows the USB state at a glance:
// asleep when USB is off, looking around while it waits for the cable or
// the PC, and hauling boxes between the PSP and the PC once linked.
// The PSP cannot see which files the PC copies, so the hauling runs the
// whole time the link is up; it means "connected", not "copying now".
#define ART_X 2
#define ART_Y 24
#define LANE  44                        // steps Nya walks between PSP and PC
enum { ART_OFF, ART_WAIT, ART_LINK };

static void art_line(int y, int pos, const char *s, int col) {
    pspDebugScreenSetXY(ART_X, y);
    ui_color(col, COL_BG);
    printf("%*s%-*s", 6 + pos, "", LANE + 14 - pos, s);
}

static void draw_art(int mode, int tick) {
    int pos = 0, box = 0;
    const char *face;
    if (mode == ART_LINK) {
        int cyc = tick % (LANE * 2);
        pos = cyc < LANE ? cyc : LANE * 2 - 1 - cyc;
        box = cyc < LANE;               // full box to the PC, empty-handed back
        face = box ? "( ^w^ )[#]" : "( ^w^ )";
    } else if (mode == ART_WAIT) {
        face = (tick % 16) < 2 ? "( -.- ) ?" : ((tick / 16) % 2 ? "( o.o )  ?" : "( o.o ) ?");
    } else {
        static const char *zz[] = { "( -.- ) z", "( -.- ) zZ", "( -.- ) zZz" };
        face = zz[(tick / 8) % 3];
    }
    art_line(ART_Y,     pos, " /\\_/\\", COL_ACCENT);
    art_line(ART_Y + 1, pos, face, COL_TEXT);

    pspDebugScreenSetXY(ART_X, ART_Y + 2);
    ui_color(COL_ACCENT2, COL_BG); printf("[PSP]");
    ui_color(mode == ART_LINK ? COL_GOOD : COL_LINE, COL_BG);
    for (int i = 0; i < LANE + 7; i++) printf(mode == ART_LINK ? "=" : "-");
    ui_color(mode == ART_LINK ? COL_ACCENT2 : COL_DIM, COL_BG); printf("[PC]");

    pspDebugScreenSetXY(ART_X, ART_Y + 3);
    ui_color(COL_DIM, COL_BG);
    if (mode == ART_LINK) {
        int ls = usb_linked_seconds(); unsigned int s = ls < 0 ? 0 : (unsigned int)ls;
        printf(L("Linked to the PC for %02u:%02u:%02u. Nya is on delivery duty.   ",
                 "Terhubung ke PC %02u:%02u:%02u. Nya siap angkut file.          "),
               s / 3600, s / 60 % 60, s % 60);
    } else if (mode == ART_WAIT) {
        printf("%-60s", L("Nya is waiting for the PC...", "Nya menunggu PC..."));
    } else {
        printf("%-60s", L("USB is off. Nya is napping.", "USB mati. Nya tidur siang."));
    }
    ui_color(COL_TEXT, COL_BG);
}

void usb_screen(void) {
    int dirty = 1, frames = 0, tick = 0, mode = -1;

    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) dirty = 1;
        if (p & PSP_CTRL_CROSS) { usb_toggle(); dirty = 1; }
        if (p & PSP_CTRL_CIRCLE) return;    // USB stays as it is

        int state = usb_on ? sceUsbGetState() : 0;
        int now = !usb_on ? ART_OFF
                : (state & PSP_USB_CONNECTION_ESTABLISHED) ? ART_LINK : ART_WAIT;
        if (now != mode) {
            mode = now; tick = 0; dirty = 1;
        }

        if (dirty) {
            dirty = 0;
            frames = 0;
            ui_header(L("USB Connection", "Koneksi USB"));
            ui_color(COL_TEXT, COL_BG); printf(L("USB status : ", "Status USB : "));
            ui_color(usb_on ? COL_GOOD : COL_DIM, COL_BG);
            printf("%s\n", usb_on ? L("ON", "NYALA") : L("off", "mati"));
            if (usb_on) {
                int cable = state & PSP_USB_CABLE_CONNECTED;
                int link  = state & PSP_USB_CONNECTION_ESTABLISHED;
                ui_color(COL_TEXT, COL_BG); printf(L("Cable      : ", "Kabel      : "));
                ui_color(cable ? COL_GOOD : COL_WARN, COL_BG);
                printf("%s\n", cable ? L("connected", "tersambung") : L("not detected", "tidak terdeteksi"));
                ui_color(COL_TEXT, COL_BG); printf(L("PC link    : ", "Ke PC      : "));
                ui_color(link ? COL_GOOD : COL_WARN, COL_BG);
                printf("%s\n", link ? L("CONNECTED", "TERHUBUNG") : L("waiting...", "menunggu..."));
                ui_color(COL_TEXT, COL_BG);
                printf(L("\nThe PC is using the PSP storage.\n",
                         "\nPenyimpanan PSP sedang dipakai PC.\n"));
                printf(L("Eject the drive on your PC before turning USB off.\n",
                         "Eject drive di PC sebelum mematikan USB.\n"));
            }
            ui_color(COL_DIM, COL_BG);
            printf(L("\nTip: hold L+R on any launcher screen to toggle USB.\n"
                     "USB stays on while you browse the launcher, and is\n"
                     "turned off when you launch homebrew or exit.\n",
                     "\nTip: tahan L+R di layar mana pun untuk USB.\n"
                     "USB tetap menyala selama kamu di launcher, dan\n"
                     "dimatikan saat menjalankan homebrew atau keluar.\n"));
            ui_color(COL_TEXT, COL_BG);
            // The note goes last: ui_note() moves the cursor to the status
            // row near the bottom, and text printed after it would scroll
            // the whole screen.
            static char err[64];
            if (last_err < 0 && plugins_usb_busy()) {
                ui_note(NOTE(NOTE_ERROR, L("RemoteJoyLite holds USB: turn it off in Plugins, restart.",
                                           "RemoteJoyLite memakai USB: matikan di Plugins, restart.")));
            } else if (last_err < 0) {
                snprintf(err, sizeof(err), L("Failed to enable USB (code 0x%08X).",
                                             "Gagal menyalakan USB (kode 0x%08X)."), last_err);
                ui_note(NOTE(NOTE_ERROR, err));
            }
            ui_footer(L("X %s   O back", "X %s   O kembali"),
                      usb_on ? L("turn USB off", "matikan USB") : L("turn USB on", "nyalakan USB"));
            draw_art(mode, tick);
        }
        if (++frames >= 6) {                // 10 steps a second
            frames = 0;
            draw_art(mode, ++tick);
        }
        sceDisplayWaitVblankStart();
    }
}
