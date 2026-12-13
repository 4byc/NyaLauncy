// Language support: every on-screen text comes in English and Indonesian.
// Write texts as L("English", "Indonesian"); lists use [LANG_COUNT][N] arrays
// indexed by g_lang. English is the default.
#ifndef LANG_H
#define LANG_H

enum { LANG_EN = 0, LANG_ID = 1, LANG_COUNT = 2 };

extern int g_lang;

#define L(en, id) (g_lang == LANG_ID ? (id) : (en))

const char *lang_name(int lang);

#endif
