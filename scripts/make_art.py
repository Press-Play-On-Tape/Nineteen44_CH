#!/usr/bin/env python3
"""Turns art/*.png into src/images/Sprites.h and .cpp (and Palettes.h).

    python3 scripts/make_art.py

Edit any PNG at the size it is, then run this and build. See-through pixels
(or magenta, FF00FF) are clear; other colours become the nearest of the 15 in
scripts/palette.py. A picture in FRAMES is a strip of frames, side by side.
art/sheet.png is a 4x preview of everything; it is not read.
"""
import sys
from pathlib import Path

from PIL import Image, ImageCms

sys.path.insert(0, str(Path(__file__).resolve().parent))
from palette import CLEAR, GAME, PAL, SPLASH, SPLASH_PAL  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
ART = ROOT / "art"
OUT = ROOT / "src" / "images"
FRAMES = {"Player": 3, "Player_Loop": 12, "Player_Fall": 4, "Fighter": 17, "Ace": 17, "Explosion": 7, "Splash_Water": 4}
SPLASH_PICTURES = {"Splash_PPOT", "Splash_Arrow", "Splash_Spindle"}


def load(path, pal):
    im = Image.open(path); icc = im.info.get("icc_profile"); rgba = im.convert("RGBA")
    if icc:                                     # some Mac editors save in a profile that shifts the colours
        import io
        try:
            rgb = ImageCms.profileToProfile(rgba.convert("RGB"), ImageCms.ImageCmsProfile(io.BytesIO(icc)), ImageCms.createProfile("sRGB"), outputMode="RGB")
            rgb.putalpha(rgba.getchannel("A")); rgba = rgb
        except ImageCms.PyCMSError:
            pass
    cache = {}
    def colour(p):
        if p not in cache:
            cache[p] = CLEAR if p[3] < 128 else min(range(16), key=lambda i: sum((a - b) ** 2 for a, b in zip(p[:3], pal[i])))
        return cache[p]
    return [[colour(rgba.getpixel((x, y))) for x in range(rgba.width)] for y in range(rgba.height)]


def span4(px):
    """w, h, then each row: the number of runs, and each run as (length - 1) << 4 | colour."""
    out = [len(px[0]), len(px)]
    for row in px:
        row = list(row)
        while row and row[-1] == CLEAR: row.pop()
        runs, i = [], 0
        while i < len(row):
            n = 1
            while i + n < len(row) and row[i + n] == row[i] and n < 16: n += 1
            runs.append((n - 1) << 4 | row[i]); i += n
        out += [len(runs)] + runs
    return out


def rgb444(c): return "0x" + "".join(f"{(v * 15 + 127) // 255:X}" for v in c)


def main():
    h, cpp, shown, total = [], [], [], 0
    pngs = sorted(p for p in ART.glob("*.png") if p.name != "sheet.png")
    for p in pngs:
        name = p.stem
        if not name.isidentifier():
            print(f"skipped {p.name}: not a usable name"); continue
        pal = SPLASH_PAL if name in SPLASH_PICTURES else PAL
        px = load(p, pal); shown.append((px, pal))
        n = FRAMES.get(name, 1)
        if len(px[0]) % n: sys.exit(f"art/{p.name} is {len(px[0])} wide: it must divide into {n} frames")
        w = len(px[0]) // n
        frames = [span4([row[i * w:(i + 1) * w] for row in px]) for i in range(n)]
        total += sum(map(len, frames))
        text = lambda d: "\n".join("    " + ",".join(map(str, d[i:i + 32])) + "," for i in range(0, len(d), 32))
        if n == 1:
            h.append(f"    extern const uint8_t {name}[];"); cpp.append(f"const uint8_t {name}[] = {{\n{text(frames[0])}\n}};")
        else:
            for i, d in enumerate(frames): cpp.append(f"static const uint8_t {name}_{i}[] = {{\n{text(d)}\n}};")
            h.append(f"    extern const uint8_t * const {name}[{n}];")
            cpp.append(f"const uint8_t * const {name}[{n}] = {{ {', '.join(f'{name}_{i}' for i in range(n))} }};")
        h.append(f"    constexpr uint8_t {name}_W = {w}, {name}_H = {len(px)};")
    note = "// Made by scripts/make_art.py from art/*.png: do not edit.\n\n"
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "Sprites.h").write_text(note + "#pragma once\n#include <stdint.h>\n\nnamespace Images {\n" + "\n".join(h) + "\n}\n")
    (OUT / "Sprites.cpp").write_text(note + '#include "Sprites.h"\n\nnamespace Images {\n' + "\n".join(cpp) + "\n}\n")
    names = "\n".join(f"    constexpr uint8_t {n} = {i};" for i, (n, _) in enumerate(GAME))
    (ROOT / "src" / "utils" / "Palettes.h").write_text(
        note.replace("art/*.png", "scripts/palette.py") + "#pragma once\n#include <stdint.h>\n\nnamespace Palettes {\n"
        f"    static const uint16_t Game[16] = {{ {', '.join(rgb444(c) for _, c in GAME)} }};\n"
        f"    static const uint16_t Splash[16] = {{ {', '.join(rgb444(c) for _, c in SPLASH)} }};\n}}\n\nnamespace Colour {{\n{names}\n}}\n")

    x = y = row = 0; place = []; W = max(300, max(len(p[0]) for p, _ in shown))
    for px, pal in shown:
        if x + len(px[0]) > W: x, y, row = 0, y + row + 3, 0
        place.append((px, pal, x, y)); x += len(px[0]) + 3; row = max(row, len(px))
    sheet = Image.new("RGB", (W, y + row), PAL[3])
    for px, pal, ox, oy in place:
        for j, r in enumerate(px):
            for i, c in enumerate(r):
                if c != CLEAR: sheet.putpixel((ox + i, oy + j), pal[c])
    sheet.resize((sheet.width * 4, sheet.height * 4), Image.NEAREST).save(ART / "sheet.png")
    print(f"{len(shown)} pictures, {total} bytes. Preview: art/sheet.png")


if __name__ == "__main__":
    main()
