#!/usr/bin/env bash
# Build EBOOT.PBP. Run from Windows with: wsl -d Ubuntu -- bash build.sh
set -e
export PSPDEV="$HOME/pspdev"
export PATH="$PSPDEV/bin:/usr/bin:/bin"
cd "$(dirname "$0")"
make "$@"
ls -l EBOOT.PBP
head -c 4 EBOOT.PBP | od -c | head -1
