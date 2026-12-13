// System Info: clocks, memory, storage, battery and model, refreshed live.
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <psppower.h>
#include <pspiofilemgr.h>
#include <kubridge.h>
#include "ui.h"
#include "lang.h"

#define printf ui_printf

// Result of devctl 0x02425818 (free/total space of a storage device)
typedef struct {
    u32 max_clusters;
    u32 free_clusters;
    u32 max_sectors;
    u32 sector_size;
    u32 sectors_per_cluster;
} StorageInfo;

int storage_mb(const char *dev, u32 *total_mb, u32 *free_mb) {
    StorageInfo info;
    StorageInfo *p = &info;
    int r = sceIoDevctl(dev, 0x02425818, &p, sizeof(p), NULL, 0);
    if (r < 0) return r;
    u64 cluster = (u64)info.sector_size * info.sectors_per_cluster;
    *total_mb = (u32)(((u64)info.max_clusters * cluster) >> 20);
    *free_mb  = (u32)(((u64)info.free_clusters * cluster) >> 20);
    return 0;
}

// When NyaLauncy runs from the PSP Go internal storage, the system redirects
// ms0: to ef0:, so the "Memory Stick" is really the internal storage again.
// Same total and free space on both means ms0: is that alias.
int ms0_is_alias(void) {
    u32 et, ef, mt, mf;
    if (storage_mb("ef0:", &et, &ef) < 0) return 0;
    if (storage_mb("ms0:", &mt, &mf) < 0) return 0;
    return et == mt && ef == mf;
}

static const char *model_name(int m) {
    switch (m) {
        case 0: return "PSP-1000";
        case 1: return "PSP-2000";
        case 2: return "PSP-3000";
        case 3: return "PSP-3000 (04g)";
        case 4: return "PSP Go (N1000)";
        case 6: return "PSP-3000 (07g)";
        case 8: return "PSP-3000 (09g)";
        case 10: return "PSP-E1000 (Street)";
        default: return "unknown";
    }
}

static void print_storage(const char *label, const char *dev) {
    u32 total, freem;
    if (storage_mb(dev, &total, &freem) < 0) {
        printf("%-16s %s\n", label, L("not available", "tidak tersedia"));
        return;
    }
    u32 used = total - freem;
    int pct = total ? (int)((u64)used * 100 / total) : 0;
    printf(L("%-16s %5u / %5u MB used (%d%%), %u MB free    \n",
             "%-16s %5u / %5u MB terpakai (%d%%), sisa %u MB  \n"), label,
           (unsigned)used, (unsigned)total, pct, (unsigned)freem);
}

// One "label  value" row; labels are padded so the values line up.
#define ROW "%-17s"

// full = 1 draws the header and footer too; full = 0 only overwrites the
// values in place, so the once-per-second refresh does not flicker.
// Every line ends with spaces so shorter values erase longer ones.
static void draw(int full) {
    if (full) {
        ui_header(L("System Info", "Info Sistem"));
        ui_note(NOTE(NOTE_INFO, L("Refreshes every second.", "Diperbarui tiap detik.")));
        ui_footer(L("O back", "O kembali"));
    }
    pspDebugScreenSetXY(0, UI_ROW_CONTENT);
    ui_color(COL_TEXT, COL_BG);

    int fw = sceKernelDevkitVersion();
    int model = kuKernelGetModel();
    ui_section(L("Device", "Perangkat"));
    printf(ROW "%s    \n", L("Model", "Model"), model_name(model));
    printf(ROW "%s    \n", "NyaLauncy", NYA_VERSION);
    printf(ROW "%d.%d%d    \n", "Firmware", (fw >> 24) & 0xF, (fw >> 16) & 0xF, (fw >> 8) & 0xF);
    {   // the stick as the PSP reports it (128 = centre), to check it works
        SceCtrlData pad; int mode = -1;
        sceCtrlGetSamplingMode(&mode);
        sceCtrlPeekBufferPositive(&pad, 1);
        printf(ROW "X %3d  Y %3d  (%s)    \n", L("Analog stick", "Stik analog"), pad.Lx, pad.Ly,
               mode == PSP_CTRL_MODE_ANALOG ? "analog" : "digital");
    }

    printf("\n"); ui_section("Clock");
    printf(ROW "%d MHz    \n", "CPU", scePowerGetCpuClockFrequencyInt());
    printf(ROW "%d MHz    \n", "Bus / GPU", scePowerGetBusClockFrequencyInt());

    printf("\n"); ui_section(L("Memory (user RAM)", "Memori (RAM user)"));
    printf(ROW "%u KB    \n", L("Free", "Sisa"), (unsigned)(sceKernelTotalFreeMemSize() >> 10));
    printf(ROW "%u KB    \n", L("Largest block", "Blok terbesar"), (unsigned)(sceKernelMaxFreeMemSize() >> 10));

    printf("\n"); ui_section(L("Storage", "Penyimpanan"));
    print_storage("Internal (ef0)", "ef0:");
    if (ms0_is_alias())
        printf("%-16s %s\n", "Memory Stick",
               L("not visible while NyaLauncy runs from internal   ",
                 "tak terlihat saat NyaLauncy jalan dari internal  "));
    else
        print_storage("Memory Stick", "ms0:");

    printf("\n"); ui_section(L("Battery", "Baterai"));
    if (scePowerIsBatteryExist()) {
        int pct  = scePowerGetBatteryLifePercent();
        int mins = scePowerGetBatteryLifeTime();
        int mv   = scePowerGetBatteryVolt();
        int temp = scePowerGetBatteryTemp();
        printf(ROW "%d%%%s            \n", L("Charge", "Isi"), pct,
               scePowerIsBatteryCharging() ? L(" (charging)", " (dicas)") :
               scePowerIsPowerOnline() ? L(" (on AC)", " (adaptor)") : "");
        // These calls return error codes (large or negative numbers) when the
        // PSP has no reading, e.g. while charging, so only show sane values.
        if (mins >= 0 && mins < 100 * 60) {
            printf(ROW, L("Time left", "Sisa waktu"));
            printf(L("%d h %02d min              \n", "%d jam %02d mnt             \n"),
                   mins / 60, mins % 60);
        } else
            printf(ROW "--                         \n", L("Time left", "Sisa waktu"));
        if (mv > 0 && mv < 10000) printf(ROW "%d.%03d V    \n", L("Voltage", "Tegangan"), mv / 1000, mv % 1000);
        else                      printf(ROW "--           \n", L("Voltage", "Tegangan"));
        if (temp > -40 && temp < 100) printf(ROW "%d C              \n", L("Temperature", "Suhu"), temp);
        else                          printf(ROW "--               \n", L("Temperature", "Suhu"));
    } else {
        printf(L("No battery detected\n", "Baterai tidak terdeteksi\n"));
    }
}

void sysinfo_screen(void) {
    int frames = 0;
    draw(1);
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & PSP_CTRL_CIRCLE) return;
        if (p & UI_REDRAW) { frames = 0; draw(1); }
        else if (++frames >= 10) { frames = 0; draw(0); }   // 6x a second (the stick readout)
        sceDisplayWaitVblankStart();
    }
}
