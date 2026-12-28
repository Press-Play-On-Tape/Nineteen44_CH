#!/bin/sh
# Plays Nineteen44 on this computer (not the board): an autopilot presses the
# buttons, and pictures are saved to scripts/host_test/shots/*.png.
#
#     sh scripts/host_test/run.sh          (from anywhere)
#
# Side by side: every screen; every flight path (drawn in shots/paths.png); and
# whole games on each level. It uses the board package's own CHGame and CHGfx
# libraries in their simulator build. Undefined behaviour or a failed check stops it.
cd "$(dirname "$0")" || exit 1
LIB=${CHGAME_PKG:-$HOME/Library/Arduino15/packages/CHGame}/hardware/ch32v/0.4.1/libraries
[ -d "$LIB" ] || { echo "no CHGame board package at $LIB"; exit 1; }
JOBS=$(sysctl -n hw.ncpu 2>/dev/null || nproc)
rm -rf shots work/game; mkdir -p work/lib work/game shots
export INC="-Iinc -I../.. -I$LIB/CHGame/src -I$LIB/CHGfx/src"
export FLAGS="-std=c++17 -O2 -g -DCHSIM -DCH32X035 -Wno-everything"
export SAN="-fsanitize=undefined,bounds -fno-sanitize-recover=undefined"

ls "$LIB"/CHGfx/src/CHGfx_*.cpp "$LIB"/CHGame/src/chgame/*.cpp | grep -v /Debug.cpp |
  xargs -P "$JOBS" -n 1 sh -c 'o=work/lib/$(basename "$0").o; [ -f "$o" ] || clang++ $FLAGS $INC -c "$0" -o "$o"' || exit 1
{ echo main.cpp; echo framebuffer.cpp; find ../../src -name '*.cpp'; } |
  xargs -P "$JOBS" -n 1 sh -c 'clang++ $FLAGS $SAN $INC -c "$0" -o work/game/$(basename "$0").o' || exit 1
clang++ $SAN work/lib/*.o work/game/*.o -o work/host || exit 1

PARTS="screens_0 paths_0 games_0 games_1 games_2"
for p in $PARTS; do
  ( perl -e 'alarm 60; exec @ARGV' ./work/host ${p%_*} ${p#*_} > work/$p.txt 2>&1 ) 2>/dev/null &
done
wait
bad=0
for p in $PARTS; do cat work/$p.txt; grep -q '^passed$' work/$p.txt || { echo "$p FAILED"; bad=1; }; done

python3 - <<'PY'
import glob, os
from PIL import Image, ImageDraw
for p in glob.glob("shots/*.ppm"):
    Image.open(p).resize((256, 256), Image.NEAREST).save(p[:-4] + ".png"); os.remove(p)
im = Image.new("RGB", (5 * 200, 3 * 200), (20, 30, 60)); d = ImageDraw.Draw(im); tracks = {}
for l in open("work/tracks.txt"):
    f, i, t, x, y = l.split(); tracks.setdefault((int(f), int(i), int(t)), []).append((float(x), float(y)))
for f in range(15):
    ox, oy = f % 5 * 200 + 36, f // 5 * 200 + 40
    d.rectangle((ox, oy, ox + 128, oy + 118), outline=(90, 110, 160)); d.text((ox, oy - 34), f"formation {f}", fill="white")
for (f, i, t), pts in tracks.items():
    d.line([(f % 5 * 200 + 36 + x, f // 5 * 200 + 40 + y) for x, y in pts], fill=[(120, 220, 120), (240, 200, 120), (255, 120, 120), (200, 200, 220)][t])
im.save("shots/paths.png")
PY
[ $bad = 0 ] && echo "all passed" || echo "FAILED"
exit $bad
