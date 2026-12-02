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
#include "lang.h"

#define printf pspDebugScreenPrintf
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

int usb_is_on(void)      { return usb_on; }
int usb_last_error(void) { return last_err; }

int usb_enable(void) {
    if (usb_on) return 0;
    int r = load_modules();
    if (r < 0) { last_err = r; return r; }
    sceUsbStart(PSP_USBBUS_DRIVERNAME, 0, 0);
    sceUsbStart(PSP_USBSTOR_DRIVERNAME, 0, 0);
    sceUsbStart(PSP_USBSTOR_EF_DRIVERNAME, 0, 0);
    r = sceUsbActivate(USB_PID);
    usb_on = 1;
    last_err = r < 0 ? r : 0;
    return r;
}

void usb_disable(void) {
    if (!usb_on) return;
    sceUsbDeactivate(USB_PID);
    sceUsbStop(PSP_USBSTOR_EF_DRIVERNAME, 0, 0);
    sceUsbStop(PSP_USBSTOR_DRIVERNAME, 0, 0);
    sceUsbStop(PSP_USBBUS_DRIVERNAME, 0, 0);
    usb_on = 0;
    last_err = 0;
}

int usb_toggle(void) {
    if (usb_on) { usb_disable(); return 0; }
    return usb_enable();
}

// Called by ui_read_pressed() every frame so the screen updates when the
// cable or PC link state changes while USB is on.
static int last_state = -1;
int usb_state_changed(void) {
    int state = usb_on ? sceUsbGetState() : 0;
    if (state == last_state) return 0;
    last_state = state;
    return 1;
}

void usb_screen(void) {
    int dirty = 1;

    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) dirty = 1;
        if (p & PSP_CTRL_CROSS) { usb_toggle(); dirty = 1; }
        if (p & PSP_CTRL_CIRCLE) return;    // USB stays as it is

        if (dirty) {
            dirty = 0;
            int state = usb_on ? sceUsbGetState() : 0;
            ui_header(L("USB Connection", "Koneksi USB"));
            static char err[64];
            if (last_err < 0) {
                snprintf(err, sizeof(err), L("Failed to enable USB (code 0x%08X).",
                                             "Gagal menyalakan USB (kode 0x%08X)."), last_err);
                ui_note(NOTE(NOTE_ERROR, err));
            }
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
            printf(L("\nTip: press L+R on any launcher screen to toggle USB.\n"
                     "USB stays on while you browse the launcher, and is\n"
                     "turned off when you launch homebrew or exit.\n",
                     "\nTip: tekan L+R di layar mana pun untuk USB.\n"
                     "USB tetap menyala selama kamu di launcher, dan\n"
                     "dimatikan saat menjalankan homebrew atau keluar.\n"));
            ui_color(COL_TEXT, COL_BG);
            ui_footer(L("X %s   O back   L+R USB", "X %s   O kembali   L+R USB"),
                      usb_on ? L("turn USB off", "matikan USB") : L("turn USB on", "nyalakan USB"));
        }
        sceDisplayWaitVblankStart();
    }
}
