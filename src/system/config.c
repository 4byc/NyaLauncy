// NYALAUNCY.CFG on the storage: loaded at start, written crash-safely
// (with NYALAUNCY.BAK kept as the previous copy).
#include <stdio.h>
#include <string.h>
#include "config.h"
#include "fsutil.h"

static char cfg_path[CFG_PATH_LEN] = "";

void cfg_init(const char *self_path) {
    if (!self_path || !self_path[0]) return;
    snprintf(cfg_path, sizeof(cfg_path), "%s", self_path);
    char *slash = strrchr(cfg_path, '/');
    if (!slash) { cfg_path[0] = '\0'; return; }
    snprintf(slash + 1, sizeof(cfg_path) - (slash + 1 - cfg_path), "NYALAUNCY.CFG");

    static char buf[CFG_TEXT_MAX];
    int n = fs_read_or_backup(cfg_path, buf, sizeof(buf) - 1);
    if (n <= 0) return;             // first start, or nothing usable: defaults
    buf[n] = '\0';
    cfg_parse(buf);
}

int cfg_pending = 0;

int cfg_save(void) {
    cfg_pending = 0;
    if (!cfg_path[0]) return -1;
    static char buf[CFG_TEXT_MAX];
    int len = cfg_format(buf, sizeof(buf));
    if (len < 0) return -1;
    return fs_write_safe(cfg_path, buf, len);
}
