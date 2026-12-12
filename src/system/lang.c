#include "lang.h"
#include "config.h"

int g_lang = LANG_EN;

const char *lang_name(int lang) {
    return lang == LANG_ID ? "Bahasa Indonesia" : "English";
}

int lang_set(int lang) {
    g_lang = (lang == LANG_ID) ? LANG_ID : LANG_EN;
    return cfg_save();
}
