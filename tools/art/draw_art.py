#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Draws Cherry's ink-and-watercolour artwork into assets/.

    python3 tools/art/draw_art.py [OUT_DIR] [ONLY]   (default: the repository's assets/)

Everything here is original: the app icon (a pair of cherries with one pink
leaf on a soft pink tile, bold enough to read at 16 px) and small cherry-tree
decorations (cherries, a sprig, a branch) with pink leaves. No blossoms: the
tree is drawn in fruit. See brush.py for how the ink and watercolour look is
made. Requires shapely.
"""
import math
import sys
from pathlib import Path

from brush import Brush
from pencil import blob, ellipse

# ---- paint box: pinks and cherry reds only (matches qml/Theme.qml)
PAPER = "#fffafc"
CHERRY = "#e45784"
CHERRY_DEEP = "#b4305f"
CHERRY_PALE = "#fde4ec"
STEM = "#9b5a6e"
LEAF = "#f2b8cc"        # leaves in pink, like the rest of the app
LEAF_INK = "#c0618a"
LEAF_PAPER = "#fff3f7"


# ---------------------------------------------------------------- parts
def leaf(sk, base, tip, width=0.42, bend=0.12, lw=0.9, vein=True):
    """A pointed leaf from base to tip, slightly curved, with a centre vein."""
    (bx, by), (tx, ty) = base, tip
    dx, dy = tx - bx, ty - by
    L = math.hypot(dx, dy)
    nx, ny = -dy / L, dx / L
    pts = []
    for t, side in ((0.0, 0), (0.22, 1), (0.55, 1), (0.85, 0.55), (1.0, 0), (0.85, -0.45), (0.55, -1), (0.22, -1)):
        half = width * L / 2 * side * math.sin(math.pi * min(1, t + 0.08)) ** 0.7
        off = bend * L * math.sin(math.pi * t)
        pts.append((bx + dx * t + nx * (half + off), by + dy * t + ny * (half + off)))
    shape = blob(pts)
    sk.fill(shape, LEAF_PAPER)
    sk.wash(shape, LEAF, 0.85, wander=max(0.2, L / 60))
    sk.shade(shape, LEAF_INK, -L / 40, -L / 30, 0.3)
    sk.ink_shape(shape, LEAF_INK, lw, strokes=2, heavy=0.4)
    if vein:
        mid = [(bx + dx * t + nx * bend * L * math.sin(math.pi * t), by + dy * t + ny * bend * L * math.sin(math.pi * t))
               for t in (0.06, 0.4, 0.8)]
        sk.ink(mid, LEAF_INK, lw * 0.7, taper=(1, L * 0.25), tips=(0.6, 0.1))


def cherry(sk, cx, cy, r, lw=1.2, light=True):
    """One round cherry with a dimple where the stem goes in and a highlight."""
    ball = ellipse(cx, cy, r, r * 0.93).union(ellipse(cx - r * 0.3, cy - r * 0.08, r * 0.72, r * 0.8)).union(
        ellipse(cx + r * 0.3, cy - r * 0.06, r * 0.72, r * 0.82)).simplify(0.2)
    sk.fill(ball, CHERRY_PALE)
    sk.wash(ball, CHERRY, 0.92, wander=max(0.3, r / 18))
    sk.shade(ball, CHERRY_DEEP, -r * 0.28, -r * 0.34, 0.6)
    sk.ink_shape(ball, CHERRY_DEEP, lw, strokes=2)
    if light:
        sk.fill(ellipse(cx - r * 0.42, cy - r * 0.3, r * 0.26, r * 0.15, -38), "#ffffff", 0.85)
        sk.fill(ellipse(cx - r * 0.12, cy - r * 0.52, r * 0.07, r * 0.05, -20), "#ffffff", 0.7)


def cherries(sk, x, y, s=1.0, rot=0.0):
    """Two cherries hanging from a little leafy twig at (x, y)."""
    def R(p):
        a = math.radians(rot)
        dx, dy = p[0] - x, p[1] - y
        return (x + dx * math.cos(a) - dy * math.sin(a), y + dx * math.sin(a) + dy * math.cos(a))
    c1, c2 = R((x - 9 * s, y + 27 * s)), R((x + 10 * s, y + 31 * s))
    sk.ink([R((x, y)), R((x - 3 * s, y + 10 * s)), (c1[0], c1[1] - 8 * s)], STEM, 1.4 * s, taper=(2, 2), tips=(0.4, 0.5))
    sk.ink([R((x, y)), R((x + 5 * s, y + 12 * s)), (c2[0], c2[1] - 8 * s)], STEM, 1.4 * s, taper=(2, 2), tips=(0.4, 0.5))
    leaf = blob([R(p) for p in [(x + 1 * s, y - 1 * s), (x + 9 * s, y - 9 * s), (x + 20 * s, y - 10 * s),
                                (x + 14 * s, y - 2 * s), (x + 5 * s, y + 1 * s)]])
    sk.fill(leaf, LEAF_PAPER)
    sk.wash(leaf, LEAF, 0.8, wander=0.4 * s)
    sk.ink_shape(leaf, LEAF_INK, 1.0 * s, strokes=1)
    sk.ink([R((x + 2 * s, y - 0.5 * s)), R((x + 15 * s, y - 7.5 * s))], LEAF_INK, 0.7 * s, taper=(1, 4), tips=(0.6, 0.1))
    for c in (c1, c2):
        r = 9 * s
        ball = ellipse(c[0], c[1], r, r * 0.95)
        sk.fill(ball, "#fde4ec")
        sk.wash(ball, CHERRY, 0.9, wander=0.5 * s)
        sk.shade(ball, CHERRY_DEEP, -2.6 * s, -3.2 * s, 0.6)
        sk.ink_shape(ball, CHERRY_DEEP, 1.2 * s, strokes=2)
        sk.fill(ellipse(c[0] - r * 0.4, c[1] - r * 0.36, r * 0.26, r * 0.16, -35), "#ffffff", 0.85)


def hang(sk, x, y, pairs, s=1.0):
    """Cherries hanging from a branch point: [(dx, dy, r), ...] relative to (x, y)."""
    for dx, dy, r in pairs:
        ex, ey = x + dx * s, y + (dy - r * 0.9) * s
        sk.ink([(x, y), (x + dx * s * 0.35, y + dy * s * 0.4), (ex, ey)], STEM, 1.2 * s, taper=(2, 2), tips=(0.5, 0.5))
    for dx, dy, r in pairs:
        cherry(sk, x + dx * s, y + dy * s, r * s, lw=1.1 * s)


class IconBrush(Brush):
    wscale = 2.1
    sketchy = False
    grainy = False


# ---------------------------------------------------------------- the app icon
def cherry_icon():
    """Two cherries on one bent stem with a leaf, on a soft pink tile."""
    sk = IconBrush(256, 256, 93, "Cherry app icon: a cherry pair with a leaf.")
    sk.defs.append('<linearGradient id="bg" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#fff0f5"/>'
                   '<stop offset="1" stop-color="#f9c4d7"/></linearGradient>'
                   '<radialGradient id="lit" cx=".38" cy=".3" r=".7"><stop offset="0" stop-color="#ffffff" '
                   'stop-opacity=".85"/><stop offset="1" stop-color="#ffffff" stop-opacity="0"/></radialGradient>')
    sk.items.append(("begin", "translate(0 0)"))   # background, written as plain SVG below
    sk.items.append(("end",))
    top = (150, 44)
    c1, c2 = (88, 178), (170, 188)
    # soft shadows under the fruit
    sk.fill(ellipse(96, 228, 40, 6), "#e993b3", 0.35)
    sk.fill(ellipse(176, 234, 36, 5), "#e993b3", 0.3)
    # stems: one thick bent stroke each, meeting at the twig
    sk.ink([top, (122, 70), (98, 110), (92, 136)], STEM, 5.0, taper=(6, 6), tips=(0.6, 0.7), tremor=0.1)
    sk.ink([top, (156, 86), (166, 122), (169, 146)], STEM, 5.0, taper=(6, 6), tips=(0.6, 0.7), tremor=0.1)
    sk.ink([(136, 50), top, (164, 40)], STEM, 6.0, taper=(4, 6), tips=(0.5, 0.3), tremor=0.1)
    leaf(sk, (158, 44), (232, 30), width=0.56, bend=-0.16, lw=2.4)
    cherry(sk, *c1, 44, lw=2.6)
    cherry(sk, *c2, 41, lw=2.6)
    svg = sk.svg

    def svg_with_bg():
        s = svg()
        bg = ('<rect x="8" y="8" width="240" height="240" rx="60" fill="url(#bg)"/>'
              '<rect x="8" y="8" width="240" height="240" rx="60" fill="url(#lit)"/>'
              '<rect x="9" y="9" width="238" height="238" rx="59" fill="none" stroke="#ffffff" stroke-opacity=".75" '
              'stroke-width="2"/>')
        return s.replace('<g transform="translate(0 0)">\n</g>', bg, 1)
    sk.svg = svg_with_bg
    return sk


# ---------------------------------------------------------------- decorations
def deco_cherries():
    sk = Brush(64, 64, 81, "Cherries, ink and watercolour.")
    cherries(sk, 32, 12, 1.15, 6)
    return sk


def deco_sprig():
    """A short twig with leaves and a cherry pair."""
    sk = Brush(120, 56, 87, "A cherry sprig, ink and watercolour.")
    sk.ink([(6, 40), (40, 32), (74, 28), (112, 16)], STEM, 1.7, taper=(3, 8), tips=(0.5, 0.1))
    sk.ink([(70, 29), (84, 12)], STEM, 1.1, taper=(1, 4), tips=(0.7, 0.2))
    leaf(sk, (30, 34), (22, 14), width=0.46, bend=0.1, lw=0.8)
    leaf(sk, (84, 12), (104, 4), width=0.5, bend=-0.12, lw=0.8)
    leaf(sk, (96, 21), (116, 30), width=0.42, bend=0.12, lw=0.8)
    hang(sk, 52, 31, [(-6, 15, 6.5), (6, 18, 6)])
    return sk


def deco_branch():
    """A cherry-tree branch with pink leaves and hanging fruit: Welcome and Overview banners."""
    sk = Brush(200, 120, 89, "A cherry-tree branch with leaves and cherries, ink and watercolour.")
    sk.ink([(4, 28), (52, 38), (104, 36), (150, 50), (196, 54)], STEM, 2.1, taper=(3, 12), tips=(0.4, 0.1))
    sk.ink([(98, 37), (118, 20), (134, 12)], STEM, 1.3, taper=(1, 5), tips=(0.6, 0.2))
    sk.ink([(30, 33), (24, 18)], STEM, 1.0, taper=(1, 3), tips=(0.6, 0.2))
    leaf(sk, (24, 18), (34, 2), width=0.46, bend=0.1)
    leaf(sk, (44, 37), (60, 58), width=0.44, bend=-0.12)
    leaf(sk, (118, 20), (104, 4), width=0.46, bend=0.12)
    leaf(sk, (134, 12), (156, 8), width=0.48, bend=-0.12)
    leaf(sk, (168, 52), (186, 36), width=0.44, bend=0.1)
    leaf(sk, (150, 50), (160, 72), width=0.4, bend=-0.1)
    hang(sk, 80, 37, [(-7, 22, 7.5), (7, 26, 7)])
    hang(sk, 138, 46, [(-4, 28, 8), (10, 24, 7.2)])
    return sk


ARTS = {
    "icons/cherry.svg": cherry_icon,
    "deco/cherries.svg": deco_cherries,
    "deco/sprig.svg": deco_sprig,
    "deco/branch.svg": deco_branch,
}


def build(out, only=None):
    for rel, fn in ARTS.items():
        if only and only not in rel:
            continue
        p = out / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(fn().svg())
        print(f"{rel}: {p.stat().st_size} bytes")


if __name__ == "__main__":
    out = Path(sys.argv[1]) if len(sys.argv) > 1 and sys.argv[1] else Path(__file__).resolve().parents[2] / "assets"
    build(out, sys.argv[2] if len(sys.argv) > 2 else None)
