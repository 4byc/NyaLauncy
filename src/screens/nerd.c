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
#include <string.h>
#include <math.h>
#include "config.h"
#include "ui.h"
#include "lang.h"
#include "sound.h"
#include "shot.h"
#include "fx.h"
#include "disc.h"
#include "player.h"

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

#define CLOCK_X 16                       // digital clock, centered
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

// ---------- analog clock ----------
// A round face drawn in pixels, with a second hand that sweeps smoothly at
// 60 fps. Only the hands are redrawn: last frame's hands are painted over in
// the background color first.
#define AC_X 240                        // analog clock, centered
#define AC_Y 58
#define AC_R 36
static float hand_ang[3] = { -1, -1, -1 };      // hour, minute, second (radians)

static void px_line(float ang, int from, int to, int thick, u32 col) {
    float s = sinf(ang), c = -cosf(ang);
    for (int d = from; d <= to; d++) {
        int x = AC_X + (int)(s * d + 0.5f), y = AC_Y + (int)(c * d + 0.5f);
        ui_px_rect(x - thick / 2, y - thick / 2, thick, thick, col);
    }
}

static void analog_face(void) {
    for (int a = 0; a < 360; a++) {             // the ring
        float r = a * 3.14159265f / 180;
        ui_px_rect(AC_X + (int)(sinf(r) * AC_R), AC_Y - (int)(cosf(r) * AC_R), 1, 1, COL_LINE);
    }
    for (int h = 0; h < 12; h++)                // hour marks, longer at 12, 3, 6, 9
        px_line(h * 3.14159265f / 6, AC_R - (h % 3 ? 4 : 8), AC_R - 2, h % 3 ? 1 : 2, h % 3 ? COL_DIM : COL_ACCENT);
    hand_ang[0] = hand_ang[1] = hand_ang[2] = -1;
}

static void analog_hands(const ScePspDateTime *t) {
    const float PI = 3.14159265f;
    float sec = t->second + t->microsecond / 1000000.0f;
    float ang[3] = {
        ((t->hour % 12) + t->minute / 60.0f) * PI / 6,
        (t->minute + sec / 60) * PI / 30,
        sec * PI / 30,
    };
    if (g_motion) ang[2] = t->second * PI / 30;      // Reduce motion: ticks once a second
    static const int len[3] = { 16, 23, 27 }, thick[3] = { 3, 2, 1 };
    for (int i = 0; i < 3; i++)
        if (hand_ang[i] >= 0) px_line(hand_ang[i], 0, len[i], thick[i], COL_BG);
    u32 col[3] = { COL_TEXT, COL_ACCENT2, COL_ACCENT };
    for (int i = 0; i < 3; i++) { px_line(ang[i], 0, len[i], thick[i], col[i]); hand_ang[i] = ang[i]; }
    ui_px_rect(AC_X - 2, AC_Y - 2, 5, 5, COL_ACCENT);
}

static const char *weekday[LANG_COUNT][7] = {
    { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" },
    { "Min", "Sen", "Sel", "Rab", "Kam", "Jum", "Sab" },
};
static const char *month[LANG_COUNT][12] = {
    { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" },
    { "Jan", "Feb", "Mar", "Apr", "Mei", "Jun", "Jul", "Agu", "Sep", "Okt", "Nov", "Des" },
};

// Date, battery, CPU (and USB when on) in one centered line under the clock.
static void draw_info(const ScePspDateTime *t) {
    int wd = sceRtcGetDayOfWeek(t->year, t->month, t->day);
    char date[32], bat[24] = "", cpu[16], usb[24] = "";
    snprintf(date, sizeof(date), "%s, %02d %s %d", weekday[g_lang][wd % 7], t->day,
             month[g_lang][(t->month + 11) % 12], t->year);
    int b = scePowerIsBatteryExist() ? scePowerGetBatteryLifePercent() : -1;
    if (b >= 0) snprintf(bat, sizeof(bat), "%d%%%s", b, scePowerIsBatteryCharging() ? " +" : "");
    snprintf(cpu, sizeof(cpu), "%d MHz", scePowerGetCpuClockFrequencyInt());
    int linked = usb_linked_seconds();
    if (linked >= 0) snprintf(usb, sizeof(usb), "USB %02d:%02d:%02d", linked / 3600 % 100, linked / 60 % 60, linked % 60);
    else if (usb_is_on()) snprintf(usb, sizeof(usb), "USB on");
    int len = strlen(date) + 3 + strlen(bat) + 3 + strlen(cpu) + (usb[0] ? 3 + strlen(usb) : 0);
    pspDebugScreenSetXY(0, 13);
    ui_color(COL_TEXT, COL_BG);
    printf("%*s", 67, "");
    pspDebugScreenSetXY((67 - len) / 2, 13);
    ui_color(COL_TEXT, COL_BG);  printf("%s   ", date);
    if (b >= 0) { ui_color(b <= 15 ? COL_BAD : b <= 35 ? COL_WARN : COL_GOOD, COL_BG); printf("%s   ", bat); }
    ui_color(COL_DIM, COL_BG);   printf("%s", cpu);
    if (usb[0]) { ui_color(COL_GOOD, COL_BG); printf("   %s", usb); }
    if (!ui_clock_ok()) {
        pspDebugScreenSetXY(27, 14);
        ui_color(COL_WARN, COL_BG); printf("%s", L("Clock reset?", "Jam ter-reset?"));
    }
}

// Nya, asleep over an open book:
//
//        /\_/\     (ears)
//       ([-]-[-])   zZz
//       (  'w'  )
//     ___u_____u___
//    / C    |  ASM \  (book)
//   /_______|_______\ (book)
#define NYA_X 15                        // Nya is printed here, then doubled in size
#define NYA_Y 18
#define NYA_W 22                        // columns of her art
#define NYA_H 6

// ---------- Nya's character per theme ----------
// Every theme has its own Nya, with her own pose, props and dreams:
//   Classic   Professor Nya: glasses, asleep on her C and ASM books
//   Midnight  Dreamer Nya: nightcap, asleep on the crescent moon
//   Sakura    Tea Nya: under the cherry tree with a cup of tea
//   Matrix    Hacker Nya: hoodie, binary eyes, still typing in her sleep
// The theme effect (fx.c) adds stars, fireflies, petals or green rain.
#define DREAM_COUNT 3
static const char *dreams[THEME_COUNT][LANG_COUNT][DREAM_COUNT] = {
    {   { "Do not disturb. Compiling dreams...", "Reading: 'MIPS for Cats', ch. 7", "zZz... um, actually... zZz" },
        { "Jangan ganggu. Compile mimpi...", "Membaca: 'MIPS untuk Kucing', bab 7", "zZz... ehm, sebenarnya... zZz" } },
    {   { "Counting stars instead of sheep.", "The moon is a very soft pillow.", "Shh... the night shift is sleeping." },
        { "Menghitung bintang, bukan domba.", "Bulan itu bantal yang empuk sekali.", "Ssst... shift malam sedang tidur." } },
    {   { "Tea, petals and a long nap.", "Hanami season: do not wake.", "One petal fell in the tea. Perfect." },
        { "Teh, kelopak bunga, tidur panjang.", "Musim hanami: jangan dibangunkan.", "Satu kelopak jatuh ke teh. Sempurna." } },
    {   { "> sudo sleep --forever", "Wake up, Nya... the Matrix has you.", "Dreaming in 0s and 1s." },
        { "> sudo sleep --forever", "Bangun, Nya... Matrix menangkapmu.", "Bermimpi dalam 0 dan 1." } },
};

static const char *subtitle(void) {
    static const char *s[THEME_COUNT][LANG_COUNT] = {
        { "~ Professor Nya is off duty ~", "~ Profesor Nya sedang libur ~" },
        { "~ Dreamer Nya is on the moon ~", "~ Nya si pemimpi di bulan ~" },
        { "~ Tea Nya under the sakura ~",   "~ Nya minum teh di bawah sakura ~" },
        { "~ Hacker Nya is AFK ~",          "~ Nya si hacker sedang AFK ~" },
    };
    return s[g_theme >= 0 && g_theme < THEME_COUNT ? g_theme : 0][g_lang];
}

static void line(int row, u32 col, const char *s) {
    pspDebugScreenSetXY(NYA_X, NYA_Y + row);
    ui_color(col, COL_BG);
    printf("%-22s", s);
}

static void draw_nya(int sec) {
    int peek = (sec % 20) == 19;               // peeks with one eye now and then
    const char *zz[] = { "z", "zZ", "zZz", "zZzZ" };
    char b[40];
    switch (g_theme) {
    case 1:                                    // Dreamer Nya on the moon
        line(0, COL_ACCENT2, sec % 2 ? "     ,-~*" : "     ,-~ *");
        line(1, COL_ACCENT, "    /\\_/\\");
        snprintf(b, sizeof(b), "   ( %s )  %s", peek ? "o.-" : "-.-", peek ? "?" : zz[sec % 4]);
        line(2, COL_TEXT, b);
        line(3, COL_TEXT, "  __(_u_u_)__");
        line(4, COL_ACCENT2, "  \\          /");
        line(5, COL_ACCENT2, "   '.______.'");
        break;
    case 2:                                    // Tea Nya under the sakura
        line(0, COL_ACCENT, sec % 3 ? "  *     .   *" : "  .  *      .");
        line(1, COL_ACCENT, "     /\\_/\\");
        snprintf(b, sizeof(b), "    ( %s )   %s", peek ? "^.o" : "^.^", peek ? "?" : zz[sec % 4]);
        line(2, COL_TEXT, b);
        line(3, COL_TEXT, sec % 4 == 0 ? "    (  w  )c[_]~" : "    (  w  )c[_] ");
        line(4, COL_DIM, "   __u___u______");
        line(5, COL_DIM, "");
        break;
    case 3:                                    // Hacker Nya
        line(0, COL_DIM, "      _____");
        line(1, COL_ACCENT, "     /\\_/\\ \\");
        snprintf(b, sizeof(b), "    ([%d]-[%d])  %s", peek, sec % 2, peek ? "?" : zz[sec % 4]);
        line(2, COL_ACCENT2, b);
        line(3, COL_TEXT, "    (  w  )");
        line(4, COL_ACCENT, "  _[=======]_");
        snprintf(b, sizeof(b), "  | > nya%s", sec % 2 ? "_ " : "  ");
        line(5, COL_ACCENT, b);
        break;
    default:                                   // Professor Nya
        line(0, COL_DIM, "");
        line(1, COL_ACCENT, "     /\\_/\\");
        snprintf(b, sizeof(b), "    (%s)   %s", peek ? "[o]-[-]" : "[-]-[-]", peek ? "?" : zz[sec % 4]);
        line(2, COL_ACCENT2, b);
        line(3, COL_TEXT, "    (  'w'  )");
        line(4, COL_WARN, "  ___u_____u___");
        line(5, COL_WARN, " / C    |  ASM \\");
        break;
    }
    // Print small, then double: Nya fills the bottom of the screen
    ui_px_scale2(NYA_X * UI_CELL_W, NYA_Y * UI_CELL_H, NYA_W * UI_CELL_W, NYA_H * UI_CELL_H);

    // Her dream, in a thought bubble above her
    int t = g_theme >= 0 && g_theme < THEME_COUNT ? g_theme : 0;
    const char *d = dreams[t][g_lang][(sec / 8) % DREAM_COUNT];
    int len = strlen(d) + 4;
    pspDebugScreenSetXY(0, 15); ui_color(COL_TEXT, COL_BG); printf("%*s", 67, "");
    pspDebugScreenSetXY((67 - len) / 2, 15);
    ui_color(COL_LINE, COL_BG); printf("( ");
    ui_color(COL_DIM, COL_BG);  printf("%s", d);
    ui_color(COL_LINE, COL_BG); printf(" )");
    pspDebugScreenSetXY(30, 16); printf(sec % 2 ? "o " : " o");
    pspDebugScreenSetXY(29, 17); printf(sec % 2 ? " ." : ". ");
    ui_color(COL_TEXT, COL_BG);
}

// ---------- music: a spinning record and what is playing ----------
// While a song plays (or is paused), the lower half shows a vinyl record
// with the song's cover as its label, like a music app, instead of the
// dream bubble and big Nya.
#define DISC_X 108
#define DISC_Y 190
#define DISC_R 56
#define MP_COL 30                       // text column of the panel
#define MP_W   34

static int   music_view = 0, music_track = -1;
static float disc_angle = 0;

static void mp_line(int row, u32 col, const char *s) {
    pspDebugScreenSetXY(MP_COL, row);
    ui_color(col, COL_BG);
    printf("%-*.*s", MP_W, MP_W, s);
}

static void draw_music(int sec) {
    int cur = player_current();
    const Id3Info *m = player_meta();
    char title[64], buf[64];
    if (m->title[0]) snprintf(title, sizeof(title), "%s", m->title);
    else player_title(cur, title, sizeof(title));
    mp_line(17, COL_DIM, player_paused() ? L("PAUSED", "DIJEDA") : L("NOW PLAYING", "SEDANG DIPUTAR"));
    mp_line(19, COL_ACCENT2, title);
    mp_line(20, COL_TEXT, m->artist[0] ? m->artist : "");
    mp_line(21, COL_DIM, m->album[0] ? m->album : "");

    // progress bar in pixels, with a dot at the current spot
    int pos = 0, dur = 0;
    player_time(&pos, &dur);
    int x0 = MP_COL * UI_CELL_W, w = (MP_W - 2) * UI_CELL_W, y = 24 * UI_CELL_H + 3;
    int fill = dur > 0 ? (pos >= dur ? w : w * pos / dur) : 0;
    ui_px_rect(x0, y - 3, w + 4, 8, COL_BG);
    ui_px_rect(x0, y, w, 2, COL_LINE);
    ui_px_rect(x0, y, fill, 2, COL_ACCENT);
    ui_px_rect(x0 + fill - 2 < x0 ? x0 : x0 + fill - 2, y - 2, 5, 6, COL_ACCENT2);
    snprintf(buf, sizeof(buf), "%d:%02d%*s%d:%02d", pos / 60, pos % 60,
             MP_W - 2 - 9, "", dur / 60, dur % 60);
    mp_line(25, COL_DIM, buf);

    static const char *mode[PLAYER_MODES] = { "Play through", "Repeat all", "Repeat one", "Shuffle" };
    int md = player_mode();
    pspDebugScreenSetXY(MP_COL, 27); ui_color(COL_DIM, COL_BG);
    printf("%-18s", md >= 0 && md < PLAYER_MODES ? mode[md] : "");
    int left = player_sleep_left();                 // the sleep timer, for falling asleep to it
    pspDebugScreenSetXY(MP_COL, 28); ui_color(left ? COL_ACCENT2 : COL_DIM, COL_BG);
    if (left) printf("Zz %d:%02d   ", left / 60, left % 60);
    else printf("          ");

    // Nya listening, with headphones and notes floating up
    const char *notes[4] = { "  ~   ~  ", " ~   ~   ", "~   ~   ~", "  ~   ~  " };
    pspDebugScreenSetXY(55, 26); ui_color(COL_ACCENT2, COL_BG); printf("%s", player_paused() ? "         " : notes[sec % 4]);
    pspDebugScreenSetXY(55, 27); ui_color(COL_ACCENT, COL_BG);  printf("  /\\_/\\  ");
    pspDebugScreenSetXY(55, 28); ui_color(COL_ACCENT, COL_BG);  printf(player_paused() ? "d( -.- )b" : (sec % 2 ? "d( ^w^ )b" : "d( ^o^ )b"));
    pspDebugScreenSetXY(55, 29); ui_color(COL_TEXT, COL_BG);    printf(" (_u_u_) ");
}

static void clear_lower(void) { ui_px_rect(0, 14 * UI_CELL_H, 480, 18 * UI_CELL_H, COL_BG); }

// Switches the lower half between the record and Nya when music starts,
// stops or changes song.
static void layout_lower(int sec) {
    int want = player_active() && player_current() >= 0;
    int track = want ? player_current() : -1;
    if (want == music_view && track == music_track) return;
    clear_lower();
    music_view = want;
    music_track = track;
    if (want) {
        disc_load(player_path(track));
        disc_draw_record(DISC_X, DISC_Y, DISC_R);
        disc_draw_label(DISC_X, DISC_Y, DISC_R, disc_angle);
        draw_music(sec);
    } else {
        draw_nya(sec);
    }
}

static void draw_frame(void) {
    ui_color(COL_TEXT, COL_BG);
    pspDebugScreenClear();
    pspDebugScreenSetXY(0, 1);
    ui_color(COL_ACCENT, COL_BG);  printf("  N E R D   M O D E");
    ui_color(COL_DIM, COL_BG);     printf("   %s", subtitle());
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
    if (g_nclock) { analog_face(); analog_hands(&t); }
    else draw_clock(&t, 1);
    draw_info(&t);
    music_view = -1;                        // forces the first layout
    disc_forget();                          // the theme may have changed the plain label
    layout_lower(0);
    fx_area(0, 20, 479, 250, 30);           // the theme effect fills the screen

    // Leaving needs 3 taps within 1.5 s, so a stray touch does not wake Nya.
    unsigned int prev = 0;
    int taps = 0, tap_timer = 0;
    while (1) {
        sceCtrlPeekBufferPositive(&pad, 1);
        usb_state_changed();                    // keeps the USB link timer right
        unsigned int now = pad.Buttons & 0xFFFF;
        const unsigned int shot = PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER | PSP_CTRL_SELECT;
        if ((now & ~prev & shot) && (now & shot) == shot) {     // L+R+SELECT: screenshot, not a tap
            char name[20];
            if (!usb_is_on() && shot_save(name, sizeof(name)) == 0) sound_play(SND_OK);
            taps = 0; draw_unlock(0);
        } else if ((now & ~prev) && !(now & shot & ~PSP_CTRL_SELECT)) {   // a new press (not part of L+R+SELECT)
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

        if (frames % 2 == 0) fx_step();
        if (music_view && frames % 2 == 1 && !player_paused()) {
            disc_angle += 6.2831853f * 0.55f / 30;      // 33 rpm
            if (disc_angle > 6.2831853f) disc_angle -= 6.2831853f;
            disc_draw_label(DISC_X, DISC_Y, DISC_R, disc_angle);
        }
        if (g_nclock) {                         // analog: hands move every frame
            sceRtcGetCurrentClockLocalTime(&t);
            analog_hands(&t);
        }
        if (++frames >= 30) {                   // twice per second
            frames = 0;
            sec++;
            sceRtcGetCurrentClockLocalTime(&t);
            if (!g_nclock) draw_clock(&t, sec % 2);
            layout_lower(sec / 2);
            if (music_view) draw_music(sec);
            if (sec % 2 == 0) {
                draw_info(&t);
                if (!music_view) draw_nya(sec / 2);
            }
        }
        sceDisplayWaitVblankStart();
    }

    fx_clear();
    ui_fx_header();
    // Swallow the wake-up press so it does not trigger anything else.
    do {
        sceCtrlPeekBufferPositive(&pad, 1);
        sceDisplayWaitVblankStart();
    } while (pad.Buttons & 0xFFFF);
}
