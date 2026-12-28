#!/usr/bin/env python3
"""Draws the first version of every picture in art/.

    python3 scripts/draw_art.py                  only pictures that are missing
    python3 scripts/draw_art.py --force NAME ... draws those again, OVER YOUR EDITS

The PNGs are the originals from then on: edit them, then run make_art.py.
The planes are small 3D models, lit and turned here, so that every angle of a
plane matches. The lettering on the result screens is made from Artwork/Horiz.
"""
import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

sys.path.insert(0, str(Path(__file__).resolve().parent))
from palette import CLEAR, PAL  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
ART = ROOT / "art"
OLD = ROOT / "Artwork" / "Horiz"
C = CLEAR

# ---- 3D planes: x = right wing, y = nose, z = up; a unit is a pixel ------------------------

SILVER, GREEN, TAN, GLASS, DARK, RED, GOLD, WHITE = range(8)
RAMP = {SILVER: [10, 11, 11, 12, 12, 1], GREEN: [6, 7, 7, 8], TAN: [10, 11, 9, 9, 9, 1], GLASS: [2, 3, 4, 1],
        DARK: [0, 10, 10, 11], RED: [13], GOLD: [14], WHITE: [12, 1]}
LOUD = {RED: 1.7, GOLD: 1.5, WHITE: 1.7, GLASS: 2.6}


def ball(c, r, mat, n=110):
    u, v = np.meshgrid(np.linspace(0, 2 * np.pi, n * 2), np.linspace(0, np.pi, n))
    d = np.stack([np.sin(v) * np.cos(u), np.cos(v), np.sin(v) * np.sin(u)], -1).reshape(-1, 3)
    nrm = d / np.array(r)
    return d * r + c, nrm / np.linalg.norm(nrm, axis=1, keepdims=True), np.full(len(d), mat)


def wing(x0, x1, lead0, lead1, back0, back1, thick, mat, z=0, vertical=False, marks=()):
    """Tapers from x0 to x1; leading and trailing edges at each end. marks: (x, y, radius, material)."""
    n = int(abs(x1 - x0) * 11) + 2
    m = int(max(lead0 - back0, lead1 - back1) * 11) + 2
    s, t = np.meshgrid(np.linspace(0, 1, n), np.linspace(0, 1, m))
    s, t = s.ravel(), t.ravel()
    lead, back = lead0 + (lead1 - lead0) * s, back0 + (back1 - back0) * s
    # rounded tips
    tip = np.sqrt(np.clip(1 - np.clip((s - .82) / .18, 0, 1) ** 2, 0, 1))
    mid = (lead + back) / 2
    y = mid + (lead - back) / 2 * (2 * t - 1) * tip
    x = x0 + (x1 - x0) * s
    h = thick * np.sqrt(np.clip(1 - (2 * t - 1) ** 2, 0, 1))
    mats = np.full(len(x), mat)
    for mx, my, r, mm in marks:
        mats[(x - mx) ** 2 + (y - my) ** 2 < r * r] = mm
    out = []
    for side in (1, -1):
        nrm = np.stack([np.zeros_like(x), .55 * (2 * t - 1), np.full_like(x, side)], -1)
        p = np.stack([x, y, z + side * h], -1)
        if vertical:
            p = np.stack([z + side * h, y, x], -1)
            nrm = nrm[:, [2, 1, 0]]
        out.append((p, nrm / np.linalg.norm(nrm, axis=1, keepdims=True), mats))
    return [np.concatenate(a) for a in zip(*out)]


def both(f):
    return [f(1), f(-1)]


def twin_boom():
    parts = [ball((0, 1.5, .4), (1.7, 5.6, 1.6), SILVER), ball((0, 2.2, 1.5), (1.0, 2.2, .9), GLASS), ball((0, 6.4, .4), (.8, .9, .8), DARK)]
    parts += both(lambda s: wing(s * .5, s * 12, 3.4, 1.7, -1.6, -.4, .6, SILVER, marks=[(s * 8.7, .75, 1.35, WHITE), (s * 11.4, .7, 1.0, GOLD)]))
    parts += both(lambda s: ball((s * 4.8, 1.5, 0), (1.35, 5.2, 1.4), SILVER))
    parts += both(lambda s: ball((s * 4.8, 6.3, 0), (.95, .9, .95), RED))
    parts += both(lambda s: ball((s * 4.8, -5, 0), (.8, 5, .8), SILVER))
    parts += both(lambda s: ball((s * 4.8, -9, .4), (.45, 1.6, 1.8), SILVER))
    parts += [wing(-5.6, 5.6, -8, -8, -10.2, -10.2, .4, SILVER)]
    return parts


def fighter(body, cowl):
    parts = [ball((0, -.5, 0), (1.45, 7.4, 1.4), body), ball((0, 5.2, 0), (1.6, 1.9, 1.5), cowl), ball((0, .6, 1.2), (.85, 2.1, .9), GLASS)]
    parts += both(lambda s: wing(s * .4, s * 8.6, 3.8, 1.9, -.6, -.1, .5, body, z=-.3, marks=[(s * 5.8, 1.3, 1.4, RED)]))
    parts += both(lambda s: wing(s * .2, s * 3.5, -5.2, -5.9, -7.6, -7.4, .35, body))
    parts += [ball((0, -6.6, .9), (.35, 1.4, 1.5), body)]
    return parts


def bomber():
    parts = [ball((0, 0, 0), (2.3, 13, 2.2), GREEN), ball((0, 10.2, .5), (1.6, 2.2, 1.6), GLASS), ball((0, 4.5, 1.9), (1.1, 2.4, .9), GLASS), ball((0, -4, 2), (1, 1.2, .8), DARK)]
    parts += both(lambda s: wing(s * .5, s * 19, 6.2, 3.2, -.6, .5, .8, GREEN, marks=[(s * 13.5, 2.3, 1.8, RED)]))
    parts += both(lambda s: ball((s * 6.5, 4.6, 0), (1.7, 4.2, 1.6), GREEN))
    parts += both(lambda s: ball((s * 6.5, 7.6, 0), (1.6, 1.5, 1.5), DARK))
    parts += both(lambda s: wing(s * .3, s * 7, -9, -10, -12.6, -12.2, .4, GREEN))
    parts += [ball((0, -11.4, 1.4), (.5, 2, 2), GREEN)]
    return parts


SS = 7


def render(parts, w, h, yaw=0., pitch=0., roll=0., scale=1., outline=True):
    """yaw clockwise from up the screen; pitch raises the nose; roll drops the right wing. Degrees."""
    p = np.concatenate([a[0] for a in parts]); n = np.concatenate([a[1] for a in parts]); m = np.concatenate([a[2] for a in parts])
    a, b, c = (math.radians(v) for v in (yaw, pitch, roll))
    R = np.array([[math.cos(c), 0, math.sin(c)], [0, 1, 0], [-math.sin(c), 0, math.cos(c)]])
    P = np.array([[1, 0, 0], [0, math.cos(b), -math.sin(b)], [0, math.sin(b), math.cos(b)]])
    Y = np.array([[math.cos(a), math.sin(a), 0], [-math.sin(a), math.cos(a), 0], [0, 0, 1]])
    M = Y @ P @ R
    p, n = p @ M.T * scale, n @ M.T
    light = np.array([0, .5, .86])                          # from ahead, the same on both sides, so a frame can be mirrored
    lit = np.clip(.08 + .84 * np.clip(n @ light, 0, 1), 0, .999)
    px = np.floor((p[:, 0] + w / 2) * SS).astype(int); py = np.floor((h / 2 - p[:, 1]) * SS).astype(int)
    ok = (px >= 0) & (px < w * SS) & (py >= 0) & (py < h * SS)
    px, py, z, lit, m = px[ok], py[ok], p[ok, 2], lit[ok], m[ok]
    order = np.argsort(z)                                   # the nearest last
    mat = np.full((h * SS, w * SS), -1); val = np.zeros((h * SS, w * SS))
    mat[py[order], px[order]] = m[order]; val[py[order], px[order]] = lit[order]
    out = np.full((h, w), C)
    for y in range(h):
        for x in range(w):
            cell = mat[y * SS:(y + 1) * SS, x * SS:(x + 1) * SS].ravel(); v = val[y * SS:(y + 1) * SS, x * SS:(x + 1) * SS].ravel()
            if (cell >= 0).mean() < .4:
                continue
            best = max(set(cell[cell >= 0]), key=lambda k: (cell == k).sum() * LOUD.get(k, 1))
            ramp = RAMP[best]
            out[y, x] = ramp[int(v[cell == best].mean() * len(ramp))]
    return edge(out) if outline else out


def edge(a, colour=0):
    solid = a != C
    near = np.zeros_like(solid)
    near[1:] |= solid[:-1]; near[:-1] |= solid[1:]; near[:, 1:] |= solid[:, :-1]; near[:, :-1] |= solid[:, 1:]
    b = a.copy(); b[near & ~solid] = colour
    return b


def strip(frames):
    return np.concatenate(frames, axis=1)


# ---- the sea, the land, the sky -------------------------------------------------------------

def noise(w, h, cell, rng):
    g = rng.random((h // cell + 3, w // cell + 3))
    y, x = np.mgrid[0:h, 0:w] / cell
    i, j = y.astype(int), x.astype(int); fy, fx = y - i, x - j
    fy, fx = fy * fy * (3 - 2 * fy), fx * fx * (3 - 2 * fx)
    return (g[i, j] * (1 - fx) + g[i, j + 1] * fx) * (1 - fy) + (g[i + 1, j] * (1 - fx) + g[i + 1, j + 1] * fx) * fy


def land(height, rng):
    """Height 0 .. 1 to colours: shallows, surf, sand, then trees lit from the top."""
    h, w = height.shape
    out = np.full((h, w), C)
    for lo, colour in ((.20, 4), (.27, 5), (.31, 9), (.42, 8), (.47, 7)):
        out[height > lo] = colour
    trees = [(x, y) for y in range(2, h - 2) for x in range(2, w - 2) if height[y, x] > .5]
    rng.shuffle(trees)
    for x, y in trees[:len(trees) // 7]:
        out[y + 1, x - 1:x + 2] = 6; out[y, x - 1:x + 2] = 7; out[y - 1, x - 1:x + 1] = 8; out[y, x + 1] = 6
    return out


def island(w, h, seed, strip_=False):
    rng = np.random.default_rng(seed)
    y, x = np.mgrid[0:h, 0:w]
    d = np.hypot((x - w / 2 + .5) / (w / 2), (y - h / 2 + .5) / (h / 2))
    out = land(np.clip(1.08 - d, 0, 1) * (.55 + .8 * noise(w, h, 9, rng)), rng)
    if strip_:                                              # an airstrip
        cx = w // 2
        out[12:h - 12, cx - 4:cx + 4] = 9; out[13:h - 13, cx - 3:cx + 3] = 11; out[15:h - 15:4, cx - 1:cx + 1] = 1
        out[20:25, cx + 6:cx + 11] = 10; out[20:23, cx + 6:cx + 11] = 12
    return out


def coast(w, h, seed):
    rng = np.random.default_rng(seed)
    y, x = np.mgrid[0:h, 0:w]
    ends = np.clip(np.minimum(y, h - 1 - y) / 14, 0, 1) ** .6
    reach = w * ends * (.55 + .5 * noise(w, h, 13, rng)[:, :1])
    return land(np.clip((reach - x) / w * 1.25 + .16, 0, 1) * (reach > 1), rng)


def cloud(w, h, seed):
    rng = np.random.default_rng(seed)
    y, x = np.mgrid[0:h, 0:w]
    top = np.full((h, w), -9.)
    for i in range(11):
        t = i / 10
        r = h * (.2 + .24 * math.sin(math.pi * t)) * rng.uniform(.8, 1.15)
        cx, cy = r + (w - 2 * r) * t, np.clip(h * rng.uniform(.38, .62), r, h - r)
        inside = r * r - (x - cx) ** 2 - (y - cy) ** 2
        top = np.maximum(top, np.where(inside > 0, np.sqrt(np.maximum(inside, 0)) + (cy - y) * .55, -9))
    out = np.where(top > -8, 5, C)
    out[top > 4.5] = 1
    out[(top <= 1) & (top > -8)] = 12
    return out


def destroyer():
    """From above, sailing down the screen."""
    w, h = 19, 60
    out = np.full((h, w), C); mid = w // 2
    for y in range(h):
        t = y / (h - 1)
        half = 7.4 * min(1, (.62 + t * 3)) * (1 if t < .55 else math.sqrt(max(0, 1 - ((t - .55) / .46) ** 2)))
        for x in range(w):
            d = abs(x - mid)
            if d <= half:
                out[y, x] = 10 if d > half - 1 else (12 if x < mid + 3 else 11)
    def box(x, y, ww, hh, top, side):
        out[y:y + hh, x:x + ww] = side; out[y:y + hh - 1, x:x + ww - 1] = top
    out[3:9, mid - 3:mid + 4] = 11; out[5, mid - 2:mid + 3] = 1; out[4:7, mid] = 1        # the aft deck
    box(mid - 3, 12, 7, 6, 11, 10); out[14:16, mid - 1:mid + 2] = 0                        # funnels
    box(mid - 3, 21, 7, 6, 11, 10); out[23:25, mid - 1:mid + 2] = 0
    box(mid - 4, 29, 9, 8, 1, 11); out[35, mid - 3:mid + 3] = 3                            # the bridge
    for y in (13, 24): out[y:y + 4, mid - 6] = 9; out[y:y + 4, mid + 6] = 9                # boats
    out[50:56, mid] = 11
    return edge(out)


def gun():
    y, x = np.mgrid[0:9, 0:9] - 4
    d = np.hypot(x, y)
    out = np.where(d < 3.4, 11, C); out[(d < 2.4) & (y < 1)] = 12
    return edge(out)


def launch(kind):
    rows = [["....9....", "...999...", "..99999..", "..9CCC9..", "..91119..", "..91119..", "..9BBB9..", "..9AAA9..", "..99999..", "..99999..", "..5...5..", ".5..5..5.", "5...5...5"],
            ["....4....", "...DDD...", "..D111D..", "..D1C1D..", "..DCCCD..", "..D9A9D..", "..D999D..", "..DDDDD..", "...5.5...", "..5...5..", ".5.....5."]][kind]
    a = np.array([[C if ch == "." else int(ch, 16) for ch in r] for r in rows])
    hull = a.copy(); hull[-3:] = C
    ink = edge(np.pad(hull, 1, constant_values=C)); wake = np.pad(a, 1, constant_values=C)
    return np.where(ink != C, ink, wake)


def wave(kind):
    a = np.full((3, 9), C)
    rows = ["..444....", "44...44..", ".......44"] if kind == 0 else ["...55....", ".44..44..", "4......4."]
    for y, r in enumerate(rows):
        for x, ch in enumerate(r):
            if ch != ".": a[y, x] = int(ch)
    return a


def bang(i, n=7, s=25):
    rng = np.random.default_rng(5)
    y, x = np.mgrid[0:s, 0:s] - s // 2
    d = np.hypot(x, y) + (noise(s, s, 4, rng) - .5) * 7
    t = i / (n - 1)
    r = 11.5 * (1 - (1 - t) ** 2.4) + 3
    out = np.full((s, s), C)
    if t < .7:
        for f, colour in ((1, 10 if t > .3 else 13), (.86, 13), (.68, 14), (.42, 1)):
            out[d < r * (f - max(0, t - .3) * .5)] = colour
    hole = (t - .45) * 1.7 * r
    if t >= .45:
        smoke = (d < r) & (d > hole)
        out[smoke & (out == C)] = 11
        if t > .6: out[d < hole] = C
        if t > .6: out[(noise(s, s, 3, rng) < (t - .4) * .95)] = C
    return out


def splash(i):
    s = 15; y, x = np.mgrid[0:s, 0:s] - 7
    d = np.hypot(x, y); r = 2 + i * 1.7
    return np.where(abs(d - r) < .8, 5, np.where(d < r * .55, 1 if i < 2 else 4, C))


def crate(letter, fill, dark):
    glyph = {"F": ["111", "1..", "11.", "1..", "1.."], "B": ["11.", "1.1", "11.", "1.1", "11."],
             "H": ["1.1", "1.1", "111", "1.1", "1.1"], "P": ["11.", "1.1", "11.", "1..", "1.."]}[letter]
    a = np.full((13, 13), fill); a[-2:] = dark; a[:, -2:] = dark; a[0] = 1; a[:, 0] = 1
    for cy in (0, 12):
        for cx in (0, 12): a[cy, cx] = C
    a[2:10, 2:10] = 0
    for y, r in enumerate(glyph):
        for x, ch in enumerate(r):
            if ch == "1": a[3 + y + (y > 2), 4 + x] = 1
    a[6, 4:7] = [1 if ch == "1" else 0 for ch in glyph[2]]
    return edge(a)


def shot(kind):
    if kind == "Bullet_Player": rows = ["1.....1", "1.....1", "E.....E", "E.....E", "D.....D"]
    elif kind == "Bullet_Single": rows = [".1.", "1E1", ".E.", ".D."]
    elif kind == "Bullet_Enemy": rows = [".DD.", "DE1D", "D1ED", ".DD."]
    else: rows = [".DDD.", "DEEED", "DE1ED", "DEEED", ".DDD."]
    return np.array([[C if ch == "." else int(ch, 16) for ch in r] for r in rows])


# ---- lettering ----------------------------------------------------------------------------------

def old(name, ramp):
    """Artwork/Horiz's one-colour lettering, coloured down its height."""
    im = Image.open(OLD / name).convert("RGBA")
    a = np.array(im); on = (a[..., :3].sum(-1) > 380) & (a[..., 3] > 127)
    ys, xs = np.where(on); on = np.pad(on[ys.min():ys.max() + 1, xs.min():xs.max() + 1], 1)
    h = on.shape[0]
    return edge(np.where(on, np.array([ramp[y * len(ramp) // h] for y in range(h)])[:, None], C))


def badge():
    im = np.array(Image.open(OLD / "USAF.png").convert("RGBA"))
    on = (im[..., :3].sum(-1) > 380) & (im[..., 3] > 127)
    h, w = on.shape; out = np.where(on, 1, 2); todo = [(x, y) for x in range(w) for y in range(h) if (x in (0, w - 1) or y in (0, h - 1)) and not on[y, x]]
    while todo:
        x, y = todo.pop()
        if 0 <= x < w and 0 <= y < h and out[y, x] == 2 and not on[y, x]:
            out[y, x] = C; todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return out


def logo():
    glyphs = {"N": ["1...1", "11..1", "11..1", "1.1.1", "1..11", "1..11", "1...1"], "I": ["111", ".1.", ".1.", ".1.", ".1.", ".1.", "111"],
              "E": ["11111", "1....", "1....", "1111.", "1....", "1....", "11111"], "T": ["11111", "..1..", "..1..", "..1..", "..1..", "..1..", "..1.."]}
    cols = np.concatenate([np.array([[ch == "1" for ch in r + "."] for r in glyphs[c]]) for c in "NINETEEN"], 1)
    word = np.pad(np.kron(cols, np.ones((2, 2), bool)), 2)
    w1 = np.where(word, np.where(np.arange(word.shape[0])[:, None] < 8, 1, 12), C)
    # the figures: a plain slab four, twice, over a wing
    S = 6; H, W = 38, 31
    y, x = (np.mgrid[0:H * S, 0:W * S] + .5) / S
    four = ((x > 17) & (x < 25) & (y > 2) & (y < 36)) | ((y > 21) & (y < 28) & (x > 2) & (x < 29)) | ((y > 2) & (y < 28) & (x < 25) & (abs(x - (17 - (y - 2) * .72 + 2.5)) < 4.6) & (x > 2))
    f = four.reshape(H, S, W, S).mean((1, 3)) > .5
    ramp = np.array([1, 14, 14, 14, 13, 13])[np.clip(np.arange(H) * 6 // H, 0, 5)][:, None]
    f1 = np.where(f, ramp, C)
    big = np.concatenate([f1, f1], 1)
    canvas = np.full((62, 112), C)
    for i, half in enumerate((54, 50, 44, 36, 26)):          # wings
        yy = 33 + i * 4
        canvas[yy:yy + 3, 56 - half:56 + half] = 12 if i < 4 else 11
        canvas[yy + 2, 56 - half:56 + half] = 11
    canvas = edge(canvas)
    def paste(a, ox, oy, shade):
        for dx, dy, col in shade + [(0, 0, None)]:
            for yy, xx in zip(*np.where(a != C)):
                if 0 <= oy + yy + dy < 62 and 0 <= ox + xx + dx < 112: canvas[oy + yy + dy, ox + xx + dx] = a[yy, xx] if col is None else col
    paste(edge(big), 25, 19, [(2, 2, 0), (1, 1, 0)])
    paste(edge(w1), (112 - w1.shape[1]) // 2 + 1, 0, [(1, 1, 0)])
    return canvas


def shape(w, h, solid, holes=(), k=8):
    """Polygons, smoothly, to a w x h grid of on and off."""
    im = Image.new("L", (w * k, h * k)); d = ImageDraw.Draw(im)
    for polys, v in ((solid, 1), (holes, 0)):
        for q in polys: d.polygon([(x * k, y * k) for x, y in q], fill=v)
    return np.array(im).reshape(h, k, w, k).mean((1, 3)) >= .5


def box(x0, y0, x1, y1): return [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def oval(x0, y0, x1, y1):
    return [((x0 + x1) / 2 + (x1 - x0) / 2 * math.cos(i * math.pi / 40), (y0 + y1) / 2 + (y1 - y0) / 2 * math.sin(i * math.pi / 40)) for i in range(80)]


# Stencil capitals 32 high, in the manner of FLYING ACES: slab serifs, thick and
# thin strokes, a gap down the middle. Width, solid, cut out, put back.
STEM = [box(3, 0, 12, 32), box(0, 0, 12, 3), box(0, 29, 12, 32)]
STENCIL = {
    "G": (28, [oval(0, -.5, 28, 32.5)], [oval(10, 3, 21, 29), box(12, 0, 15, 32), box(15, 11, 28, 32)],
          [box(16, 17, 28, 20), box(18, 17, 26, 32), box(15, 29, 20, 32), [(26, 0), (26, 11), (23, 11), (19, 3), (23, 3)]]),
    "A": (28, [[(10, 0), (17, 0), (26, 30), (16, 30)], [(9.5, 4), (12, 11), (6, 30), (2.5, 30)], box(8, 19, 14, 22), box(0, 29, 10, 32), box(13, 29, 28, 32)], [], []),
    "M": (32, [box(3, 0, 6, 32), box(0, 0, 9, 3), box(0, 29, 9, 32), [(5, 0), (13, 0), (18.5, 20), (15.5, 29)], [(19.5, 5), (19.5, 15), (18.5, 17), (17, 13)],
               box(21, 0, 30, 32), box(21, 0, 32, 3), box(19, 29, 32, 32)], [], []),
    "E": (27, STEM + [box(15, 0, 27, 3), [(27, 0), (27, 11), (24, 11), (19, 3)], box(15, 14, 21, 17), box(18, 10, 21, 21), box(15, 29, 27, 32), [(27, 32), (27, 20), (24, 20), (19, 29)]], [], []),
    "O": (29, [oval(0, -.5, 29, 32.5)], [oval(10, 3, 19, 29), box(13, 0, 16, 32)], []),
    "V": (28, [box(0, 0, 14, 3), [(2, 2), (12, 2), (18, 23), (15, 32)], box(17, 0, 28, 3), [(21, 2), (24.5, 2), (18.7, 20), (17, 14)]], [], []),
    "R": (29, [oval(4, 0, 28, 17)], [oval(8, 3, 19, 14), box(0, 0, 15, 32)], STEM + [box(15, 0, 18, 3), box(15, 14, 18, 17), [(16, 15), (22, 15), (28, 30), (19, 30)], box(18, 29, 29, 32)]),
}


def big_word(word, colour):
    parts = []
    for ch in word:
        w, solid, holes, more = STENCIL[ch]
        on = shape(w, 32, solid, holes)
        if more: on |= shape(w, 32, more)
        parts += [on, np.zeros((32, 2), bool)]
    on = np.pad(np.concatenate(parts[:-1], 1), ((1, 2), (1, 2)))
    a = edge(np.where(on, colour, C))
    shadow = np.zeros_like(on); shadow[1:, 1:] = (a != C)[:-1, :-1]
    a[shadow & (a == C)] = 0
    return a


def star(s=17):
    """Five points, folded down the middle of each: one side in the light."""
    m, R, r_ = s / 2, s / 2 - .6, (s / 2 - .6) * .42
    pts = [(m + (r_ if i & 1 else R) * math.sin(i * math.pi / 5), m + .5 - (r_ if i & 1 else R) * math.cos(i * math.pi / 5)) for i in range(10)]
    whole = shape(s, s, [pts]); a = np.where(whole, 14, C)
    for i in range(10):
        lit = shape(s, s, [[(m, m + .5), pts[i], pts[(i + 1) % 10]]])
        a[whole & lit] = 14 if i % 2 == 0 else 9
    return edge(np.pad(a, 1, constant_values=C))


def success():
    a = old("MissionSuccess.png", [1, 1, 14, 14, 14])
    a[a == 0] = C; a[12:, :7] = C; a[12:, 57:] = C          # its two stars: the game draws Star.png there
    return edge(a)


P38, ZERO, ACE, BOMB = twin_boom(), fighter(GREEN, DARK), fighter(TAN, RED), bomber()


def loop_frame(i):
    """The loop: over backwards, nearest the eye (so biggest) at the top."""
    a = i * 30
    return render(P38, 33, 33, pitch=a, scale=1 + .22 * (1 - math.cos(math.radians(a))) / 2)


PICTURES = {
    "Player": lambda: strip([render(P38, 29, 25, roll=r) for r in (0, 20, 40)]),
    "Player_Loop": lambda: strip([loop_frame(i) for i in range(12)]),
    "Player_Fall": lambda: strip([render(P38, 25, 25, yaw=i * 35, roll=20, scale=.86 - i * .17) for i in range(4)]),
    "Fighter": lambda: strip([render(ZERO, 21, 21, yaw=i * 11.25) for i in range(17)]),
    "Ace": lambda: strip([render(ACE, 21, 21, yaw=i * 11.25) for i in range(17)]),
    "Bomber": lambda: render(BOMB, 41, 31, yaw=180),
    "Destroyer": destroyer, "Gun": gun,
    "Launch_1": lambda: launch(0), "Launch_2": lambda: launch(1),
    "Wave_1": lambda: wave(0), "Wave_2": lambda: wave(1),
    "Island_1": lambda: island(48, 42, 3), "Island_2": lambda: island(36, 32, 8), "Island_3": lambda: island(58, 60, 21, True),
    "Coast": lambda: coast(22, 92, 4),
    "Cloud_1": lambda: cloud(46, 24, 2), "Cloud_2": lambda: cloud(34, 18, 7),
    "Explosion": lambda: strip([bang(i) for i in range(7)]),
    "Splash_Water": lambda: strip([splash(i) for i in range(4)]),
    "Item_Fuel": lambda: crate("F", 13, 10), "Item_Bullets": lambda: crate("B", 14, 10),
    "Item_Health": lambda: crate("H", 7, 6), "Item_Power": lambda: crate("P", 4, 2),
    "Bullet_Player": lambda: shot("Bullet_Player"), "Bullet_Single": lambda: shot("Bullet_Single"),
    "Bullet_Enemy": lambda: shot("Bullet_Enemy"), "Bullet_Ace": lambda: shot("Bullet_Ace"),
    "Title_Logo": logo, "Badge": badge,
    "Word_Success": success,
    "Word_Game": lambda: big_word("GAME", 1), "Word_Over": lambda: big_word("OVER", 14),
    "Star": star,
    "Word_Complete": lambda: old("MissionOver_01.png", [1, 1, 8, 8]),
    "Word_Aces": lambda: old("FlyingAces_01.png", [1, 1, 14, 14]),
}


def main():
    args = sys.argv[1:]; force = "--force" in args
    names = [a for a in args if a != "--force"]
    if force and not names:
        sys.exit("--force needs the names of the pictures to draw again (or ALL)")
    ART.mkdir(exist_ok=True)
    for name, draw in PICTURES.items():
        path = ART / f"{name}.png"
        if names and names != ["ALL"] and name not in names: continue
        if path.exists() and not force: continue
        a = np.asarray(draw())
        rgba = np.array([(*c, 255) for c in PAL[:15]] + [(0, 0, 0, 0)], np.uint8)[a]
        Image.fromarray(rgba, "RGBA").save(path)
        print(f"art/{name}.png  {a.shape[1]} x {a.shape[0]}")


if __name__ == "__main__":
    main()
