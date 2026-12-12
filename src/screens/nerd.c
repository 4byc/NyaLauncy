// Nerd Mode: a calm, low-power screen with a big ASCII clock, the date,
// battery and USB state, and Nya the NerdCat dozing over a book.
// Opens by holding SELECT, from Settings, or by itself after 60 s idle.
// Tap any button 3 times quickly to leave. Only small parts are repainted
// twice per second.
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <psppower.h>
#include <psprtc.h>
#include <stdio.h>
#include "ui.h"
#include "lang.h"
#include "sound.h"

#define printf pspDebugScreenPrintf

// 3x5 digit font; every cell is drawn twice as wide for chunkier digits.
static const char *font[10][5] = {
    { "###", "# #", "# #", "# #", "###" },
    { "  #", "  #", "  #", "  #", "  #" },
    { "###", "  #", "###", "#  ", "###" },
    { "###", "  #", "###", "  #", "###" },
    { "# #", "# #", "###", "  #", "  #" },
    { "###", "#  ", "###", "  #", "###" },
    { "###", "#  ", "###", "# #", "###" },
    { "###", "  #", "  #", "  #", "  #" },
    { "###", "# #", "###", "# #", "###" },
    { "###", "# #", "###", "  #", "###" },
};

#define CLOCK_X 5
#define CLOCK_Y 4

static void big_digit(int x, int y, int d) {
    for (int r = 0; r < 5; r++) {
        pspDebugScreenSetXY(x, y + r);
        for (const char *c = font[d][r]; *c; c++)
            printf(*c == '#' ? "##" : "  ");
    }
}

static void draw_clock(const ScePspDateTime *t, int colon_on) {
    ui_color(COL_ACCENT2, COL_BG);
    big_digit(CLOCK_X,      CLOCK_Y, t->hour / 10);
    big_digit(CLOCK_X + 8,  CLOCK_Y, t->hour % 10);
    big_digit(CLOCK_X + 20, CLOCK_Y, t->minute / 10);
    big_digit(CLOCK_X + 28, CLOCK_Y, t->minute % 10);
    ui_color(COL_ACCENT, COL_BG);
    pspDebugScreenSetXY(CLOCK_X + 16, CLOCK_Y + 1); printf(colon_on ? "##" : "  ");
    pspDebugScreenSetXY(CLOCK_X + 16, CLOCK_Y + 3); printf(colon_on ? "##" : "  ");
}

static const char *weekday[LANG_COUNT][7] = {
    { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" },
    { "Min", "Sen", "Sel", "Rab", "Kam", "Jum", "Sab" },
};
static const char *month[LANG_COUNT][12] = {
    { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" },
    { "Jan", "Feb", "Mar", "Apr", "Mei", "Jun", "Jul", "Agu", "Sep", "Okt", "Nov", "Des" },
};

static void draw_info(const ScePspDateTime *t) {
    const int x = 46;
    int wd = sceRtcGetDayOfWeek(t->year, t->month, t->day);

    pspDebugScreenSetXY(x, CLOCK_Y);
    ui_color(COL_TEXT, COL_BG);
    printf("%s, %02d %s %d  ", weekday[g_lang][wd % 7], t->day,
           month[g_lang][(t->month + 11) % 12], t->year);

    pspDebugScreenSetXY(x, CLOCK_Y + 1);
    ui_color(COL_WARN, COL_BG);
    printf("%-20s", ui_clock_ok() ? "" : L("Clock reset?", "Jam ter-reset?"));

    pspDebugScreenSetXY(x, CLOCK_Y + 2);
    if (scePowerIsBatteryExist()) {
        int b = scePowerGetBatteryLifePercent();
        ui_color(COL_DIM, COL_BG);  printf("%-8s", L("Battery", "Baterai"));
        ui_color(b <= 15 ? COL_BAD : b <= 35 ? COL_WARN : COL_GOOD, COL_BG);
        printf("%3d%%%s   ", b, scePowerIsBatteryCharging() ? " +" : "  ");
    }

    pspDebugScreenSetXY(x, CLOCK_Y + 3);
    ui_color(COL_DIM, COL_BG);  printf("USB     ");
    int linked = usb_linked_seconds();
    ui_color(usb_is_on() ? COL_GOOD : COL_DIM, COL_BG);
    if (linked >= 0)                            // time linked to the PC
        printf("PC %02d:%02d:%02d", linked / 3600 % 100, linked / 60 % 60, linked % 60);
    else
        printf("%-11s", usb_is_on() ? L("on", "nyala") : L("off", "mati"));

    pspDebugScreenSetXY(x, CLOCK_Y + 4);
    ui_color(COL_DIM, COL_BG);  printf("CPU     ");
    ui_color(COL_TEXT, COL_BG); printf("%d MHz  ", scePowerGetCpuClockFrequencyInt());
}

// Nya, asleep over an open book:
//
//        /\_/\     (ears)
//       ([-]-[-])   zZz
//       (  'w'  )
//     ___u_____u___
//    / C    |  ASM \  (book)
//   /_______|_______\ (book)
#define NYA_X 6
#define NYA_Y 15

#define DREAM_COUNT 5
static const char *dreams[LANG_COUNT][DREAM_COUNT] = {
    {
        "Do not disturb. Compiling dreams...",
        "Dreaming in hexadecimal.",
        "Reading: 'MIPS for Cats', ch. 7",
        "Five more minutes of RAM, please.",
        "zZz... um, actually... zZz",
    },
    {
        "Jangan ganggu. Compile mimpi...",
        "Bermimpi dalam heksadesimal.",
        "Membaca: 'MIPS untuk Kucing', bab 7",
        "Lima menit lagi RAM-nya, please.",
        "zZz... ehm, sebenarnya... zZz",
    },
};

static void draw_nya(int sec) {
    int peek = (sec % 20) == 19;               // peeks with one eye now and then
    const char *zz[] = { "z    ", "zZ   ", "zZz  ", "zZzZ " };

    pspDebugScreenSetXY(NYA_X, NYA_Y);
    ui_color(COL_ACCENT, COL_BG);  printf("     /\\_/\\");

    pspDebugScreenSetXY(NYA_X, NYA_Y + 1);
    ui_color(COL_TEXT, COL_BG);    printf("    (");
    ui_color(COL_ACCENT2, COL_BG); printf(peek ? "[o]-[-]" : "[-]-[-]");
    ui_color(COL_TEXT, COL_BG);    printf(")   ");
    ui_color(COL_DIM, COL_BG);     printf("%s", peek ? "?    " : zz[sec % 4]);

    pspDebugScreenSetXY(NYA_X, NYA_Y + 2);
    ui_color(COL_TEXT, COL_BG);    printf("    (  '");
    ui_color(COL_ACCENT, COL_BG);  printf("w");
    ui_color(COL_TEXT, COL_BG);    printf("'  )");

    pspDebugScreenSetXY(NYA_X, NYA_Y + 3);
    ui_color(COL_WARN, COL_BG);    printf("  ___");
    ui_color(COL_TEXT, COL_BG);    printf("u");
    ui_color(COL_WARN, COL_BG);    printf("_____");
    ui_color(COL_TEXT, COL_BG);    printf("u");
    ui_color(COL_WARN, COL_BG);    printf("___");

    pspDebugScreenSetXY(NYA_X, NYA_Y + 4);
    ui_color(COL_WARN, COL_BG);    printf(" / C    |  ASM \\");

    pspDebugScreenSetXY(NYA_X, NYA_Y + 5);
    ui_color(COL_WARN, COL_BG);    printf("/_______|_______\\");

    pspDebugScreenSetXY(NYA_X + 26, NYA_Y + 2);
    ui_color(COL_DIM, COL_BG);
    printf("%-36.36s", dreams[g_lang][(sec / 8) % DREAM_COUNT]);
    ui_color(COL_TEXT, COL_BG);
}

static void draw_frame(void) {
    ui_color(COL_TEXT, COL_BG);
    pspDebugScreenClear();
    pspDebugScreenSetXY(0, 1);
    ui_color(COL_ACCENT, COL_BG);  printf("  N E R D   M O D E");
    ui_color(COL_DIM, COL_BG);     printf(L("   ~ Nya is off duty ~", "   ~ Nya sedang libur ~"));
    ui_color(COL_LINE, COL_BG);
    pspDebugScreenSetXY(0, 2);
    for (int i = 0; i < 67; i++) printf("-");
    pspDebugScreenSetXY(0, 32);
    for (int i = 0; i < 67; i++) printf("-");
    ui_color(COL_TEXT, COL_BG);
}

// Footer: how to leave, with a little progress indicator for the taps.
static void draw_unlock(int taps) {
    pspDebugScreenSetXY(1, 33);
    if (taps == 0) {
        ui_color(COL_DIM, COL_BG);
        printf("%-50s", L("Tap any button 3x to wake Nya up",
                          "Tekan tombol apa saja 3x untuk membangunkan Nya"));
        return;
    }
    ui_color(COL_TEXT, COL_BG);   printf("%-11s", L("Wake up:", "Bangun:"));
    for (int i = 0; i < 3; i++) {
        ui_color(i < taps ? COL_ACCENT : COL_LINE, COL_BG);
        printf(i < taps ? "(*) " : "( ) ");
    }
    ui_color(COL_DIM, COL_BG);    printf("%-27s", L("  keep tapping!", "  terus tekan!"));
    ui_color(COL_TEXT, COL_BG);
}

void nerd_mode_screen(void) {
    ScePspDateTime t;
    SceCtrlData pad;
    int frames = 0, sec = 0;

    // Wait until every button is released, so the button that opened
    // Nerd Mode does not close it right away.
    do {
        sceCtrlPeekBufferPositive(&pad, 1);
        sceDisplayWaitVblankStart();
    } while (pad.Buttons & 0xFFFF);

    draw_frame();
    draw_unlock(0);
    sceRtcGetCurrentClockLocalTime(&t);
    draw_clock(&t, 1);
    draw_info(&t);
    draw_nya(0);

    // Leaving needs 3 taps within 1.5 s, so a stray touch does not wake Nya.
    unsigned int prev = 0;
    int taps = 0, tap_timer = 0;
    while (1) {
        sceCtrlPeekBufferPositive(&pad, 1);
        usb_state_changed();                    // keeps the USB link timer right
        unsigned int now = pad.Buttons & 0xFFFF;
        if (now & ~prev) {                      // a new press
            taps++;
            tap_timer = 90;
            if (taps >= 3) { sound_play(SND_MEOW); break; }
            draw_unlock(taps);
        }
        prev = now;
        if (taps > 0 && --tap_timer <= 0) {     // too slow: start over
            taps = 0;
            draw_unlock(0);
        }

        if (++frames >= 30) {                   // twice per second
            frames = 0;
            sec++;
            sceRtcGetCurrentClockLocalTime(&t);
            draw_clock(&t, sec % 2);
            if (sec % 2 == 0) {
                draw_info(&t);
                draw_nya(sec / 2);
            }
        }
        sceDisplayWaitVblankStart();
    }

    // Swallow the wake-up press so it does not trigger anything else.
    do {
        sceCtrlPeekBufferPositive(&pad, 1);
        sceDisplayWaitVblankStart();
    } while (pad.Buttons & 0xFFFF);
}
