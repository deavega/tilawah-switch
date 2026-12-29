#!/bin/bash
# simulator: bash sim.sh skrip...   (keluaran /tmp/sw/*.png)
cd "$(dirname "$0")"; mkdir -p /tmp/sw; rm -f /tmp/sw/*.ppm; gcc -g -O1 -fsanitize=address,undefined -fno-sanitize=alignment -DHOST -Wall -Wno-misleading-indentation -Wno-format-truncation -Wno-unused-function src/app.c src/gambar.c src/salat.c src/host.c -lm -o /tmp/sw/host || exit 1
echo "$@" | ASAN_OPTIONS=detect_leaks=0 /tmp/sw/host romfs/quran.dat ${SV:-/tmp/sw/save.dat} /tmp/sw; for f in /tmp/sw/*.ppm; do [ -f $f ] && convert $f ${f%.ppm}.png; done
