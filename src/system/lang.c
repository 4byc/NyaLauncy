#include "lang.h"
#include "config.h"

int g_lang = LANG_EN;

const char *lang_name(int lang) {
    return lang == LANG_ID ? "Bahasa Indonesia" : "English";
}
