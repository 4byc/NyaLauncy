#!/usr/bin/env bash
# Runs the PC tests of the PSP-free core code. From the repo root:
#   bash tests/run.sh
set -u
cd "$(dirname "$0")/.."
F="-std=c99 -Wall -Wextra -fsanitize=address,undefined -Isrc -Isrc/core -Isrc/system"
fail=0
for t in config plugins library crc32 id3; do
    gcc $F -o /tmp/nya_t_$t tests/test_${t}_core.c src/core/${t}_core.c && /tmp/nya_t_$t | tail -1 || fail=1
done
gcc $F -o /tmp/nya_t_iso tests/test_isoinfo.c src/core/isoinfo_core.c && /tmp/nya_t_iso | tail -1 || fail=1
exit $fail
