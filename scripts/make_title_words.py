#!/usr/bin/env python3
"""Draws the title's words for another name, in the style of
Images/banner_wordsonly.png (the Lode Runner words): chunky italic letters,
light grey with a dark grey shade down their right edges and along their
bottoms, a black outline and drop shadow, on clear (magenta).

    python3 scripts/make_title_words.py        # Images/banner_wordsonly_bulliondash.png

The letters are drawn upright below (X: the letter, c: a cut, drawn as shade,
splitting a letter into strokes, .: nothing), capitals and ascenders 28 rows,
lower case 22 (the last row of each is its bottom shade), then:

  - shaded: the two pixels at a letter's right edge (or before a cut) and its
    bottom pixels are dark grey;
  - outlined in black: a pixel left and above, three right and two below,
    and every hole inside a letter;
  - slanted: one pixel left for every five rows down.

Edit the pixels of the result by hand as you like: the game reads the PNG.
"""
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "Images" / "banner_wordsonly_bulliondash.png"

LIGHT, SHADE, BLACK, CLEAR = (181, 182, 187), (76, 69, 62), (0, 0, 0), (255, 0, 255)
CAP, LOWER = 28, 22
SLANT = 5                       # rows for each pixel of slant
GAP = 1                         # between letters (black)

GLYPHS = {
    "B": """
XXXXXXXXXXXXXXXXX....
XXXXXXXXXXXXXXXXXXX..
XXXXXXXXXXXXXXXXXXXX.
XXXXXXXXXXXXXXXXXXXX.
XXXXXXXXXXXXXXXXXXXX.
XXXXXXXXXXXXXXXXXXXX.
XXXXXXXXXX..XXXXXXXX.
XXXXXXXXXX..XXXXXXXX.
XXXXXXXXXX..XXXXXXXX.
XXXXXXXXXX..XXXXXXXX.
XXXXXXXXXXXXXXXXXXXX.
XXXXXXXXXXXXXXXXXXX..
XXXXXXXXXXXXXXXXXX...
XXXXXXXXXXXXXXXXXXX..
XXXXXXXXXXXXXXXXXXXX.
XXXXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXXX.
XXXXXXXXXXXXXXXXXXX..
XXXXXXXXXXXXXXXXX....
""",
    "D": """
XXXXXXXXXXXXXXXXX....
XXXXXXXXXXXXXXXXXXX..
XXXXXXXXXXXXXXXXXXXX.
XXXXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXX...XXXXXXXX
XXXXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXXX.
XXXXXXXXXXXXXXXXXXX..
XXXXXXXXXXXXXXXXX....
""",
    "u": """
XXXXXXXXX.XXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXX
.XXXXXXXXXXXXXXXXXX
..XXXXXXXXXXXXXXXXX
...XXXXXXXXXXXXXXX.
""",
    "n": """
XXXXXXXXXXXXXXXX...
XXXXXXXXXXXXXXXXX..
XXXXXXXXXXXXXXXXXX.
XXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXXcXXXXXXXXX
XXXXXXXXX.XXXXXXXXX
""",
    "o": """
..XXXXXXXXXXXXXXX..
.XXXXXXXXXXXXXXXXX.
XXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXX
XXXXXXXXX..XXXXXXXX
XXXXXXXXX..XXXXXXXX
XXXXXXXXX..XXXXXXXX
XXXXXXXXX..XXXXXXXX
XXXXXXXXX..XXXXXXXX
XXXXXXXXX..XXXXXXXX
XXXXXXXXX..XXXXXXXX
XXXXXXXXX..XXXXXXXX
XXXXXXXXX..XXXXXXXX
XXXXXXXXX..XXXXXXXX
XXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXX
.XXXXXXXXXXXXXXXXXX
..XXXXXXXXXXXXXXXX.
...XXXXXXXXXXXXXX..
""",
    "a": """
.XXXXXXXXXXXXXXXX..
XXXXXXXXXXXXXXXXXX.
XXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXX
.........XXXXXXXXXX
.........XXXXXXXXXX
.........XXXXXXXXXX
..XXXXXXXXXXXXXXXXX
.XXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXX
XXXXXXXXX..XXXXXXXX
XXXXXXXXX..XXXXXXXX
XXXXXXXXX..XXXXXXXX
XXXXXXXXX..XXXXXXXX
XXXXXXXXX..XXXXXXXX
XXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXXX
.XXXXXXXXXXXXXXXXXX
..XXXXXXXXXXXXXXXXX
...XXXXXXXXXXXXXXXX
""",
    "s": """
...XXXXXXXXXXXXX..
.XXXXXXXXXXXXXXXX.
XXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXX
XXXXXXXXXX........
XXXXXXXXXX........
XXXXXXXXXX........
XXXXXXXXXXXXXXXXX.
XXXXXXXXXXXXXXXXXX
.XXXXXXXXXXXXXXXXX
..XXXXXXXXXXXXXXXX
...XXXXXXXXXXXXXXX
........XXXXXXXXXX
........XXXXXXXXXX
........XXXXXXXXXX
........XXXXXXXXXX
XXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXXX
XXXXXXXXXXXXXXXXX.
.XXXXXXXXXXXXXXXX.
..XXXXXXXXXXXXXX..
""",
    "l": "\n".join(["XXXXXXXXX."] + ["XXXXXXXXXX"] * (CAP - 1)),
    "i": "\n".join(["XXXXXXXXX."] + ["XXXXXXXXXX"] * 3 + [".........."] * 2
                   + ["XXXXXXXXXX"] * LOWER),
}
# h: l's stem, then n.
GLYPHS["h"] = "\n".join(["XXXXXXXXX.........."] + ["XXXXXXXXXX........."] * 5
                        + ["XXXXXXXXX" + r[9:] if k < 3 else r
                           for k, r in enumerate(GLYPHS["n"].strip().splitlines())])

# The words: (text, top row, left column), upright, before the slant.
LINES = [("Bullion", 2, 4), ("Dash", 32, 33)]


def glyph(ch):
    rows = GLYPHS[ch].strip("\n").splitlines()
    w = max(len(r) for r in rows)
    rows = [r.ljust(w, ".") for r in rows]
    if len(rows) not in (CAP, LOWER):
        raise SystemExit(f"{ch}: {len(rows)} rows")
    return rows


def main():
    letters = []                                    # (x, y, rows)
    for text, top, left in LINES:
        x = left
        for ch in text:
            rows = glyph(ch)
            letters.append((x, top + CAP - len(rows), rows))
            x += len(rows[0]) + GAP

    W = max(x + len(r[0]) for x, _, r in letters) + 4
    H = max(y + len(r) for _, y, r in letters) + 3
    colour = {}                                     # (x, y) -> colour, upright
    body = set()
    for lx, ly, rows in letters:
        cells = {(lx + i, ly + j): ch for j, r in enumerate(rows) for i, ch in enumerate(r) if ch != "."}
        body |= set(cells)
        for (x, y), ch in cells.items():
            right1, right2 = cells.get((x + 1, y)), cells.get((x + 2, y))
            edge = right1 is None or right2 is None or right1 == "c" or ch == "c" or (x, y + 1) not in cells
            colour[(x, y)] = SHADE if edge else LIGHT

    outline = set()
    for x, y in body:
        for dx in range(-1, 4):
            for dy in range(-1, 3):
                outline.add((x + dx, y + dy))

    # Holes: whatever the outside cannot reach.
    outside, todo = set(), [(-1, -1)]
    while todo:
        p = todo.pop()
        if p in outside or p in outline or p in body:
            continue
        if not (-1 <= p[0] <= W and -1 <= p[1] <= H):
            continue
        outside.add(p)
        x, y = p
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]

    # Slant, then fit to 128 wide.
    def slanted(x, y):
        return x - y // SLANT

    pixels = {}
    for y in range(-1, H + 1):
        for x in range(-1, W + 1):
            p = (x, y)
            if p in colour:
                c = colour[p]
            elif p in outline or p not in outside:
                c = BLACK
            else:
                continue
            pixels[(slanted(x, y), y)] = c

    xs = [x for x, _ in pixels]
    ys = [y for _, y in pixels]
    w = max(xs) - min(xs) + 1
    if w > 128:
        raise SystemExit(f"the words are {w} wide: at most 128")
    ox = min(xs) - (128 - w) // 2
    oy = min(ys) - 1
    im = Image.new("RGB", (128, max(ys) - oy + 2), CLEAR)
    for (x, y), c in pixels.items():
        im.putpixel((x - ox, y - oy), c)
    im.save(OUT)
    print(f"wrote {OUT.relative_to(ROOT)}: {im.width} x {im.height}")


if __name__ == "__main__":
    main()
