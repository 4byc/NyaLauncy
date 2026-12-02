#!/usr/bin/env bash
# Install the prebuilt pspdev toolchain into $HOME/pspdev (no sudo needed).
# You still need `make` and a host compiler: sudo apt-get install build-essential
set -e
cd "$HOME"
curl -fsSL -o pspdev.tgz https://github.com/pspdev/pspdev/releases/latest/download/pspdev-ubuntu-latest-x86_64.tar.gz
tar -xzf pspdev.tgz
rm -f pspdev.tgz
grep -q PSPDEV "$HOME/.bashrc" || printf 'export PSPDEV=$HOME/pspdev\nexport PATH=$PATH:$PSPDEV/bin\n' >> "$HOME/.bashrc"
"$HOME/pspdev/bin/psp-gcc" --version | head -1
command -v make || echo "make is missing: run 'sudo apt-get install build-essential'"
