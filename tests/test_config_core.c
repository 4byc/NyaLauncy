// NYALAUNCY.CFG format tests on a PC:
//   gcc -I.. test_config_core.c ../config_core.c -o test_config && ./test_config
#include <stdio.h>
#include <string.h>
#include "config.h"
#include "lang.h"

int g_lang = LANG_EN;       // normally defined in lang.c

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

static void reset(void) {
    g_lang = LANG_EN; g_idle = IDLE_1MIN; g_autostart = 0; g_sound = 1; g_dev = 0; g_theme = 0;
    g_recent_count = g_fav_count = g_stats_count = 0;
    g_mvol = 10; g_mbass = g_mtreble = 0;
}

static char big[CFG_TEXT_MAX];

int main(void) {
    char text[512], out[2048];

    // Normal file, CRLF line endings
    reset();
    strcpy(text, "lang=id\r\ntheme=2\r\nidle=3\r\nautostart=1\r\nsound=0\r\ndev=1\r\nrecent=ef0:/ISO/A.iso\r\nrecent=ef0:/ISO/B.iso\r\n");
    cfg_parse(text);
    CHECK(g_lang == LANG_ID && g_idle == IDLE_5MIN && g_autostart == 1 && g_sound == 0 && g_dev == 1);
    CHECK(g_theme == 2);
    CHECK(g_recent_count == 2 && !strcmp(g_recent[0], "ef0:/ISO/A.iso"));

    // Round trip: format then parse gives the same settings
    int len = cfg_format(out, sizeof(out));
    CHECK(len > 0);
    reset();
    cfg_parse(out);
    CHECK(g_lang == LANG_ID && g_idle == IDLE_5MIN && g_autostart == 1 && g_sound == 0 && g_dev == 1 && g_recent_count == 2);
    CHECK(!strcmp(g_recent[1], "ef0:/ISO/B.iso"));

    // Music volume and tone survive a round trip; bad values are ignored
    reset();
    strcpy(text, "mvol=4\nmbass=-2\nmtreble=3\n");
    cfg_parse(text);
    CHECK(g_mvol == 4 && g_mbass == -2 && g_mtreble == 3);
    len = cfg_format(out, sizeof(out));
    g_mvol = 10; g_mbass = g_mtreble = 0;
    cfg_parse(out);
    CHECK(g_mvol == 4 && g_mbass == -2 && g_mtreble == 3);
    reset();
    strcpy(text, "mvol=11\nmbass=9\n");
    cfg_parse(text);
    CHECK(g_mvol == 10 && g_mbass == 0);

    // Damaged or unknown content is ignored, defaults stay
    reset();
    strcpy(text, "garbage\nidle=99\nlang=xx\nunknown=1\n=\nrecent=\n");
    cfg_parse(text);
    CHECK(g_lang == LANG_EN && g_idle == IDLE_1MIN && g_autostart == 0 && g_sound == 1 && g_dev == 0 && g_recent_count == 0);
    CHECK(g_theme == 0);

    // Empty file
    reset();
    text[0] = '\0';
    cfg_parse(text);
    CHECK(g_idle == IDLE_1MIN && g_recent_count == 0);

    // Recently played: newest first, no duplicates, at most RECENT_MAX
    reset();
    for (int i = 0; i < RECENT_MAX + 2; i++) {
        char p[32];
        snprintf(p, sizeof(p), "ef0:/ISO/%d.iso", i);
        recent_add(p);
    }
    CHECK(g_recent_count == RECENT_MAX);
    CHECK(!strcmp(g_recent[0], "ef0:/ISO/6.iso"));
    recent_add("ef0:/ISO/4.iso");                   // already in the list: moves to the top
    CHECK(g_recent_count == RECENT_MAX && !strcmp(g_recent[0], "ef0:/ISO/4.iso"));
    CHECK(!strcmp(g_recent[1], "ef0:/ISO/6.iso") && recent_index("ef0:/ISO/4.iso") == 0);
    int dup = 0;
    for (int i = 0; i < g_recent_count; i++) dup += !strcmp(g_recent[i], "ef0:/ISO/4.iso");
    CHECK(dup == 1);

    // Too-small buffer is reported, not overflowed
    CHECK(cfg_format(out, 8) == -1);

    // Favorites: toggle on and off, no duplicates, limit respected
    reset();
    CHECK(fav_toggle("ef0:/ISO/A.iso") == 1 && fav_index("ef0:/ISO/A.iso") == 0);
    CHECK(fav_toggle("ef0:/ISO/B.iso") == 1 && g_fav_count == 2);
    CHECK(fav_toggle("ef0:/ISO/A.iso") == 0 && g_fav_count == 1);
    CHECK(fav_index("ef0:/ISO/A.iso") == -1 && !strcmp(g_fav[0], "ef0:/ISO/B.iso"));
    for (int i = 0; i < FAV_MAX + 3; i++) {
        char p[32];
        snprintf(p, sizeof(p), "ms0:/ISO/%d.iso", i);
        fav_toggle(p);
    }
    CHECK(g_fav_count == FAV_MAX && fav_toggle("ms0:/ISO/new.iso") == -1);

    // Play statistics: counting, newest first, oldest dropped when full
    reset();
    stats_record("ef0:/ISO/A.iso", 20261201);
    stats_record("ef0:/ISO/B.iso", 20261202);
    stats_record("ef0:/ISO/A.iso", 20261203);
    const PlayStat *s = stats_find("ef0:/ISO/A.iso");
    CHECK(s && s->count == 2 && s->last == 20261203 && s == &g_stats[0]);
    CHECK(stats_find("ef0:/ISO/B.iso")->count == 1 && g_stats_count == 2);
    CHECK(stats_find("ef0:/ISO/none.iso") == NULL);
    for (int i = 0; i < STATS_MAX; i++) {
        char p[32];
        snprintf(p, sizeof(p), "ef0:/ISO/x%d.iso", i);
        stats_record(p, 20261204);
    }
    CHECK(g_stats_count == STATS_MAX);
    CHECK(stats_find("ef0:/ISO/A.iso") == NULL && stats_find("ef0:/ISO/B.iso") == NULL);  // oldest gone
    CHECK(!strcmp(g_stats[0].path, "ef0:/ISO/x63.iso"));

    // Everything survives a save and load, even a full config
    reset();
    g_lang = LANG_ID; g_autostart = 1;
    for (int i = 0; i < RECENT_MAX; i++) { char p[64]; snprintf(p, sizeof(p), "ef0:/ISO/Recent %d.iso", i); recent_add(p); }
    for (int i = 0; i < FAV_MAX; i++)    { char p[64]; snprintf(p, sizeof(p), "ef0:/ISO/RPG/Favorite game %d.iso", i); fav_toggle(p); }
    for (int i = 0; i < STATS_MAX; i++)  { char p[96]; snprintf(p, sizeof(p), "ms0:/ISO/Racing/A rather long game name %d (USA).iso", i); stats_record(p, 20261100 + i % 28); }
    len = cfg_format(big, sizeof(big));
    CHECK(len > 0);
    reset();
    cfg_parse(big);
    CHECK(g_lang == LANG_ID && g_autostart == 1);
    CHECK(g_recent_count == RECENT_MAX && g_fav_count == FAV_MAX && g_stats_count == STATS_MAX);
    CHECK(fav_index("ef0:/ISO/RPG/Favorite game 31.iso") >= 0);
    CHECK(stats_find("ms0:/ISO/Racing/A rather long game name 0 (USA).iso") != NULL);

    // Bad stat and fav lines are skipped
    reset();
    strcpy(text, "stat=abc\nstat=0,20261201,x\nstat=2,20261201,\nfav=\nfav=ef0:/a\nfav=ef0:/a\nstat=3,20261130,ef0:/b,c.iso\n");
    cfg_parse(text);
    CHECK(g_stats_count == 1 && g_stats[0].count == 3 && !strcmp(g_stats[0].path, "ef0:/b,c.iso"));
    CHECK(g_fav_count == 1);

    // Clock checks: a flat battery resets the PSP clock to an old date
    reset(); g_last_seen = 0;
    CHECK(clock_plausible(20261202, 0));
    CHECK(!clock_plausible(20000101, 0));              // reset to the factory date
    CHECK(!clock_plausible(20261101, 20261202));       // went backwards
    CHECK(clock_remember(20261202) == 1 && g_last_seen == 20261202);
    CHECK(clock_remember(20261202) == 0);              // same day: nothing to save
    CHECK(clock_remember(20000101) == 0 && g_last_seen == 20261202);   // bad date not stored
    CHECK(clock_remember(20261203) == 1 && g_last_seen == 20261203);
    len = cfg_format(out, sizeof(out));
    g_last_seen = 0;
    cfg_parse(out);
    CHECK(g_last_seen == 20261203);

    // A moved game keeps its recent, favorite and statistics entries
    reset();
    recent_add("ef0:/ISO/A.iso"); recent_add("ef0:/ISO/B.iso");
    fav_toggle("ef0:/ISO/A.iso");
    stats_record("ef0:/ISO/A.iso", 20261203);
    CHECK(cfg_rename_path("ef0:/ISO/A.iso", "ms0:/ISO/RPG/A.iso") == 3);
    CHECK(recent_index("ms0:/ISO/RPG/A.iso") == 1 && recent_index("ef0:/ISO/A.iso") == -1);
    CHECK(fav_index("ms0:/ISO/RPG/A.iso") >= 0 && stats_find("ms0:/ISO/RPG/A.iso") != NULL);
    CHECK(recent_index("ef0:/ISO/B.iso") == 0);              // others untouched
    CHECK(cfg_rename_path("ef0:/ISO/none.iso", "x") == 0);

    // Idle frames
    g_idle = IDLE_OFF;  CHECK(idle_frames() == 0);
    g_idle = IDLE_30S;  CHECK(idle_frames() == 30 * 60);

    printf(fails ? "%d test(s) FAILED\n" : "All tests passed\n", fails);
    return fails != 0;
}
