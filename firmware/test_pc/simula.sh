#!/usr/bin/env bash
# Disegna le schermate vere del firmware in PNG e le stressa con 60.000 tocchi casuali.
# Uso: LGFX=<cartella LovyanGFX 1.3.2> firmware/test_pc/simula.sh [cartella di uscita]
# Serve libsdl2-dev. Se gli header SDL2 sono altrove: SDL_FLAGS="-I..." SDL_LIB=<libSDL2.so>
set -euo pipefail
FW=$(cd "$(dirname "$0")/.." && pwd)
LGFX=${LGFX:-$FW/.pio/libdeps/cyd/LovyanGFX}
OUT=$(realpath -m "${1:-/tmp/spin_sim}")
[ -d "$LGFX/src" ] || { echo "LovyanGFX non trovata in $LGFX: compila prima con pio o imposta LGFX"; exit 1; }
L=$(cd "$LGFX/src" && pwd); LIB=${SDL_LIB:--lSDL2}
I="-DLGFX_SDL -I$L ${SDL_FLAGS:--I/usr/include}"
mkdir -p "$OUT/obj" "$OUT/png"; cd "$OUT"
if [ ! -f lib.a ]; then
  { find "$L"/lgfx/Fonts/efont "$L"/lgfx/Fonts/IPA "$L"/lgfx/utility "$L"/lgfx/v1 -maxdepth 1 \( -name '*.c' -o -name '*.cpp' \)
    find "$L"/lgfx/v1/panel "$L"/lgfx/v1/touch "$L"/lgfx/v1/platforms/sdl \( -name '*.c' -o -name '*.cpp' \); } > elenco
  export I
  xargs -P 6 -I{} sh -c 'case "$1" in *.c) C=gcc;; *) C="g++ -std=c++17";; esac; $C -w -O1 $I -c "$1" -o "obj/$(echo "$1" | md5sum | cut -c1-12).o"' _ {} < elenco
  ar rcs lib.a obj/*.o
fi
g++ -std=c++17 -O1 -g -fsanitize=address,undefined $I "$FW/test_pc/simula_schermi.cpp" lib.a $LIB -lpthread -ldl -o sim
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT      # archivio di prova, sempre vuoto
ASAN_OPTIONS=detect_leaks=0 ./sim png "$D" | grep -v LovyanGFX
echo "Immagini in $OUT/png"
