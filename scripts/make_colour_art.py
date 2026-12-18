#!/usr/bin/env python3
"""16-colour art for Lode Runner on CHGame.

The game's images are the Arduboy's one-bit ones, in src/images/Images.h. Any
of them can have a 16-colour version, drawn instead on CHGame:

  1. Images/ holds a PNG of every image the game draws, one per frame,
     named after the image in the code (exported from Images.h the first
     time this runs, and whenever one is missing), and palette.txt, the 16
     colours.
  2. Edit any of the PNGs in those colours. Keep each the same size.
  3. Run this script. The images drawn with chGame.drawImage() go into
     src/images/DrawImages.h, all of them. Of the rest, every PNG that
     differs from the Arduboy image becomes a colour version in
     src/images/ColourImages.h; the others still draw from the one-bit data
     and cost nothing. Then rebuild the sketch.

    python3 scripts/make_colour_art.py            # export what is missing, then convert
    python3 scripts/make_colour_art.py --reset    # export every PNG again, losing edits

How the PNGs read, by how the game draws the image:

  - Tiles, the title, the HUD, the splash (drawn as an opaque box): every
    pixel is drawn. Transparent pixels draw as black.
  - The men, enemies, menus, messages and arrows (drawn over what is there,
    with chGame.drawImage()): only opaque pixels are drawn. Exported, the
    background is transparent. These are always drawn from their PNGs
    (src/images/DrawImages.h), changed or not; their one-bit originals are
    kept, uncompiled, in src/images/OneBitOriginals.h. The arrows' black
    masks are added in: black wherever the arrow's PNG is clear.
  - numbers_hud_*.png, the scoreboard's digits (drawn over the white HUD):
    only opaque pixels are drawn; exported, black digits on transparency.
    numbers_*.png are the same digits in the level message, drawn as a box.

Colours are matched to palette.txt (exactly, or the nearest, with a
warning). Palette colour 15 is "clear": it is never drawn, so a PNG can use
it, or transparency, for pixels to leave alone. Colours 0 and 1 are also the
black and white the one-bit images draw in.

The title is made for CHGame, with no one-bit original (NEW_ART):
banner_brick.png (one brick of the wall), banner_wordsonly.png (the
words) and banner_wordsonly_bulliondash.png (the words for BULLION_DASH),
any size, drawn with chGame.drawImage().

The enemies have their own images, Enemy*.png (from Images/EnemyX.png),
except for rebirth, where they borrow man_Rebirth_*.png: those borrowed
frames are drawn through palette.txt's "enemy:" remap (say "enemy: 1=8" for
red where the player is white).

The colour art is compressed (CHGame's span4 runs), but it takes flash: this
prints what it costs. Once an image in STRIPPABLE (the tiles, the
splash, the HUD bars, ...) has colour versions for every way it is drawn, its
one-bit data is left out (ColourReplaced.h). Keep the Arduino IDE's "Sketch uses" figure at most
50,176 bytes: CHGame keeps both its save pages while the program ends below
0xF500 (and one below 0xF600).
"""
import re
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
IMAGES_H = ROOT / "src/images/Images.h"
ORIGINALS_H = ROOT / "src/images/OneBitOriginals.h"   # the drawn images' one-bit data (not compiled)
ART = ROOT / "Images"
PALETTE = ART / "palette.txt"
OUT = ROOT / "src/images/ColourImages.h"
REPLACED = ROOT / "src/images/ColourReplaced.h"
DRAWN = ROOT / "src/images/DrawImages.h"

# Images that Images.h can cut down to their size (#ifdef LR_COLOUR_<name>)
# once every way the game draws them has a colour version: the big ones.
STRIPPABLE = ("levelElementImgs", "PPOT", "PPOT_Arrow", "PPOT_Spindle", "brickDiggingImgs",
              "HUD_00", "HUD_01", "HUD_02", "HUD_03")

# Images whose colour version may be a different size from the one-bit one
# (only the height: the game centres them on the screen). They are among
# STRIPPABLE, so once resized the one-bit data is left out.
RESIZABLE = ()

CLEAR = 15
OVERWRITE, ERASE, DRAW = "Overwrite", "Erase", "Draw"

# Every image the game draws: (name in Images.h, how it is drawn, the PNG
# file name stem, labels for its frames or None).
TILES = ["Blank", "Brick", "Solid", "Ladder", "Rail", "FallThrough", "Gold", "Brick_1", "Brick_2",
         "Brick_3", "Brick_4", "Brick_Transition", "Brick_Close_1", "Brick_Close_2", "Brick_Close_3",
         "Brick_Close_4"]
MANIFEST = [
    ("PPOT", OVERWRITE, "PPOT", None),
    ("PPOT_Arrow", OVERWRITE, "PPOT_Arrow", None),
    ("PPOT_Spindle", OVERWRITE, "PPOT_Spindle", None),
    ("levelSelect", OVERWRITE, "levelSelect", None),
    ("menuOptionStart", DRAW, "menuOptionStart", None),
    ("menuOption", DRAW, "menuOption", None),
    ("menuArrow", DRAW, "menuArrow", None),
    ("levelElementImgs", OVERWRITE, "levelElementImgs", TILES),
    ("brickDiggingImgs", OVERWRITE, "brickDiggingImgs", ["1", "2", "3", "4"]),
    ("man_StandingStill", DRAW, "man_StandingStill", None),
    ("man1", DRAW, "man1", None),
    ("man2", DRAW, "man2", None),
    ("man3", DRAW, "man3", None),
    ("man_LaddderLeft", DRAW, "man_LaddderLeft", None),
    ("man_LaddderRight", DRAW, "man_LaddderRight", None),
    ("man7", DRAW, "man7", None),
    ("man8", DRAW, "man8", None),
    ("man9", DRAW, "man9", None),
    ("man11", DRAW, "man11", None),
    ("man12", DRAW, "man12", None),
    ("man_Rebirth_1", DRAW, "man_Rebirth_1", None),
    ("man_Rebirth_2", DRAW, "man_Rebirth_2", None),
    ("man_Rebirth_3", DRAW, "man_Rebirth_3", None),
    ("enemy0", DRAW, "Enemy0", None),
    ("enemy1", DRAW, "Enemy1", None),
    ("enemy2", DRAW, "Enemy2", None),
    ("enemy3", DRAW, "Enemy3", None),
    ("enemy5", DRAW, "Enemy5", None),
    ("enemy6", DRAW, "Enemy6", None),
    ("enemy7", DRAW, "Enemy7", None),
    ("enemy8", DRAW, "Enemy8", None),
    ("enemy9", DRAW, "Enemy9", None),
    ("enemy11", DRAW, "Enemy11", None),
    ("enemy12", DRAW, "Enemy12Burn", None),
    ("arrow_TL", DRAW, "arrow_TL", None),
    ("arrow_TM", DRAW, "arrow_TM", None),
    ("arrow_TR", DRAW, "arrow_TR", None),
    ("arrow_ML", DRAW, "arrow_ML", None),
    ("arrow_MR", DRAW, "arrow_MR", None),
    ("arrow_BL", DRAW, "arrow_BL", None),
    ("arrow_BM", DRAW, "arrow_BM", None),
    ("arrow_BR", DRAW, "arrow_BR", None),
    ("arrow_TL_Sml", DRAW, "arrow_TL_Sml", None),
    ("arrow_TM_Sml", DRAW, "arrow_TM_Sml", None),
    ("arrow_TR_Sml", DRAW, "arrow_TR_Sml", None),
    ("arrow_ML_Sml", DRAW, "arrow_ML_Sml", None),
    ("arrow_MR_Sml", DRAW, "arrow_MR_Sml", None),
    ("arrow_BL_Sml", DRAW, "arrow_BL_Sml", None),
    ("arrow_BM_Sml", DRAW, "arrow_BM_Sml", None),
    ("arrow_BR_Sml", DRAW, "arrow_BR_Sml", None),
    ("tryAgain", DRAW, "tryAgain", None),
    ("gameOver", DRAW, "gameOver", None),
    ("levelChange", DRAW, "levelChange", None),
    ("victory", DRAW, "victory", None),
    ("numbers", OVERWRITE, "numbers", [str(i) for i in range(10)]),
    ("numbers", ERASE, "numbers_hud", [str(i) for i in range(10)]),
    ("HUD_00", OVERWRITE, "HUD_00", None),
    ("HUD_01", OVERWRITE, "HUD_01", None),
    ("HUD_02", OVERWRITE, "HUD_02", None),
    ("HUD_03", OVERWRITE, "HUD_03", None),
]

# Art made for CHGame, with no one-bit original: (name in the code, PNG stem),
# drawn with chGame.drawImage() at whatever size the PNG is.
NEW_ART = [
    ("titleBrick", "banner_brick"),             # the title's wall, one brick
    ("titleWords", "banner_wordsonly"),         # the title's words
    ("titleWordsBullionDash", "banner_wordsonly_bulliondash"),   # the same, as Bullion Dash (scripts/make_title_words.py)
]

# The arrows were drawn over a mask in BLACK: the mask goes into the arrow's
# colour art, as black wherever the PNG leaves a pixel clear.
MASKS = {f"arrow_{d}{s}": f"arrow_{d}{s}_mask" for d in ("TL", "TM", "TR", "ML", "MR", "BL", "BM", "BR")
         for s in ("", "_Sml")}

DEFAULT_PALETTE = """\
# Lode Runner's 16 colours on CHGame, for scripts/make_colour_art.py.
#
# index  red green blue  name (each 0-255)
# Colours 0 and 1 are also what the one-bit (unedited) images draw in.
# Colour 15 is "clear": never drawn. Its colour is what to paint in a PNG for
# pixels to leave alone (transparency works too).

0     0   0   0  black
1   255 255 255  white
2    29  43  83  dark blue
3   126  37  83  purple
4     0 135  81  dark green
5   171  82  54  brown
6    95  87  79  dark grey
7   194 195 199  light grey
8   255   0  77  red
9   255 163   0  orange
10  255 236  39  yellow
11    0 228  54  green
12   41 173 255  blue
13  131 118 156  lavender
14  255 119 168  pink
15  255   0 255  clear

# When an enemy is reborn it borrows the player's rebirth frames, drawn
# through this remap:
# "from=to" palette indices, for example "enemy: 1=8" draws white as red.
enemy:
"""


# --- The one-bit images ------------------------------------------------------------

def read_images():
    text = IMAGES_H.read_text() + ORIGINALS_H.read_text()
    text = re.sub(r"#ifndef LR_DEBUG(.*?)#else.*?#endif", r"\1", text, flags=re.S)
    text = re.sub(r"#ifdef LR_COLOUR_\w+\n.*?#else\n(.*?)#endif", r"\1", text, flags=re.S)   # the full data
    text = re.sub(r"//[^\n]*", "", text)
    return {name: [int(v, 0) for v in re.findall(r"0x[0-9a-fA-F]+|\b\d+\b", body)]
            for name, body in re.findall(r"const uint8_t PROGMEM (\w+)\[\] = \{(.*?)\};", text, re.S)}


def decode_sprite(v):
    """Arduboy Sprites format: w, h, then frames of pages of vertical bytes."""
    w, h = v[0], v[1]
    pages = (h + 7) // 8
    frames = []
    for f in range((len(v) - 2) // (w * pages)):
        base = 2 + f * w * pages
        frames.append([[(v[base + (y // 8) * w + x] >> (y % 8)) & 1 for x in range(w)] for y in range(h)])
    return w, h, frames


def decode_compressed(v):
    """Arduboy2's drawCompressed format: a bit stream of alternating spans."""
    bits = [(b >> i) & 1 for b in v for i in range(8)]
    pos = 0

    def read(n):
        nonlocal pos
        r = 0
        for i in range(n):
            r |= bits[pos] << i
            pos += 1
        return r

    w, h, colour = read(8) + 1, read(8) + 1, read(1)
    rows = (h + 7) // 8
    px = [[0] * w for _ in range(rows * 8)]
    i = 0
    while i < w * rows * 8:
        length = 1
        while read(1) == 0:
            length += 2
        for _ in range(read(length) + 1):
            page, r = divmod(i, w * 8)
            px[page * 8 + r % 8][r // 8] = colour
            i += 1
        colour ^= 1
    return w, h, [px[:h]]


def as_indices(frame, mode):
    """The one-bit frame as palette indices, as the game draws it."""
    on, off = {OVERWRITE: (1, 0), ERASE: (0, CLEAR), DRAW: (1, CLEAR)}[mode]
    return [[on if p else off for p in row] for row in frame]


# --- The palette ------------------------------------------------------------------------

def read_palette():
    if not PALETTE.exists():
        ART.mkdir(parents=True, exist_ok=True)
        PALETTE.write_text(DEFAULT_PALETTE)
        print(f"wrote {PALETTE.relative_to(ROOT)}")
    colours = {}
    remap = list(range(16))
    for line in PALETTE.read_text().splitlines():
        line = line.split("#")[0].strip()
        if not line:
            continue
        if line.startswith("enemy:"):
            for a, b in re.findall(r"(\d+)\s*=\s*(\d+)", line):
                if not (0 <= int(a) < 16 and 0 <= int(b) < 15):
                    sys.exit(f"palette.txt: enemy remap {a}={b}: colours 0-15 to 0-14")
                remap[int(a)] = int(b)
            continue
        m = re.match(r"(\d+)\s+(\d{1,3})\s+(\d{1,3})\s+(\d{1,3})\b", line)     # index red green blue
        if m:
            rgb = tuple(int(v) for v in m.group(2, 3, 4))
            if max(rgb) > 255:
                sys.exit(f"palette.txt: '{line}': red, green and blue are 0-255")
        else:
            m = re.match(r"(\d+)\s+#?([0-9A-Fa-f]{6})\b", line)                       # index RRGGBB (hex)
            if not m:
                sys.exit(f"palette.txt: cannot read '{line}'")
            rgb = tuple(int(m.group(2)[i:i + 2], 16) for i in (0, 2, 4))
        colours[int(m.group(1))] = rgb
    if sorted(colours) != list(range(16)):
        sys.exit("palette.txt: needs exactly the colours 0 to 15")
    return [colours[i] for i in range(16)], remap


# --- PNGs ---------------------------------------------------------------------------------

def png_path(stem, labels, k):
    if labels is None:
        return ART / f"{stem}.png"
    return ART / f"{stem}_{k:02d}_{labels[k]}.png" if stem == "levelElementImgs" else ART / f"{stem}_{labels[k]}.png"


def export(path, indices, palette):
    h, w = len(indices), len(indices[0])
    im = Image.new("RGBA", (w, h))
    for y in range(h):
        for x in range(w):
            c = indices[y][x]
            im.putpixel((x, y), (0, 0, 0, 0) if c == CLEAR else palette[c] + (255,))
    im.save(path)


def read_png(path, w, h, palette, warnings):
    im = Image.open(path).convert("RGBA")
    if im.size != (w, h):
        sys.exit(f"{path.relative_to(ROOT)} is {im.size[0]}x{im.size[1]}: it must stay {w}x{h}")
    out = []
    inexact = 0
    for y in range(h):
        row = []
        for x in range(w):
            r, g, b, a = im.getpixel((x, y))
            if a < 128:
                row.append(CLEAR)
                continue
            best = min(range(16), key=lambda i: sum((p - q) ** 2 for p, q in zip(palette[i], (r, g, b))))
            if palette[best] != (r, g, b):
                inexact += 1
            row.append(best)
        out.append(row)
    if inexact:
        warnings.append(f"{path.relative_to(ROOT)}: {inexact} pixels not in the palette, drawn in the nearest colour")
    return out


# --- span4 ------------------------------------------------------------------------------------

def span4(indices):
    """CHGame's span4 art: w, h, then per row a run count and runs of
    (length - 1) << 4 | colour, colour 15 = clear (trailing clear left out)."""
    h, w = len(indices), len(indices[0])
    out = [w, h]
    for row in indices:
        runs = []
        x = 0
        while x < w:
            c = row[x]
            n = 1
            while x + n < w and row[x + n] == c and n < 16:
                n += 1
            runs.append(((n - 1) << 4) | c)
            x += n
        while runs and runs[-1] & 15 == CLEAR:
            runs.pop()
        out += [len(runs)] + runs
    return out


def rgb565(c):
    r, g, b = c
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


# --- Main -----------------------------------------------------------------------------------------

def main():
    reset = "--reset" in sys.argv
    images = read_images()
    palette, remap = read_palette()
    ART.mkdir(parents=True, exist_ok=True)

    exported = 0
    sizes = {}                  # RESIZABLE images: the height of their colour art
    entries = []                # (name, mode, data): looked up by their one-bit image
    drawn_images = []           # (name, data): DRAW images, always from their PNGs
    warnings = []

    for name, mode, stem, labels in MANIFEST:
        w, h, frames = decode_compressed(images[name]) if mode == DRAW else decode_sprite(images[name])
        if labels is not None and len(labels) != len(frames):
            sys.exit(f"{name} has {len(frames)} frames, the manifest {len(labels)}")

        coloured = []
        changed = False
        for k, frame in enumerate(frames):
            mono = as_indices(frame, mode)
            path = png_path(stem, labels, k)
            if reset or not path.exists():
                export(path, mono, palette)
                exported += 1
            art_h = h
            if name in RESIZABLE and path.exists():
                pw, art_h = Image.open(path).size
                if pw != w or not 0 < art_h <= 128:
                    sys.exit(f"{path.relative_to(ROOT)} must be {w} wide and at most 128 high")
            art = read_png(path, w, art_h, palette, warnings)
            if name in MASKS:
                _, _, (mask,) = decode_compressed(images[MASKS[name]])
                art = [[0 if a == CLEAR and mr[x] else a for x, a in enumerate(ar)] for ar, mr in zip(art, mask)]
            sizes[name] = art_h
            if mode == OVERWRITE:       # drawn as a box: clear is black, as in the one-bit image
                same = all(a == m or (a == CLEAR and m == 0) for ar, mr in zip(art, mono) for a, m in zip(ar, mr))
            else:
                same = art == mono
            changed |= not same or art_h != h
            coloured.append(art)

        if changed or mode == DRAW:
            blobs = [span4(a) for a in coloured]
            data = [len(blobs)]
            offset = 1 + 2 * len(blobs)
            for b in blobs:
                data += [offset & 0xFF, offset >> 8]
                offset += len(b)
            for b in blobs:
                data += b
            if mode == DRAW:
                drawn_images.append((name, data))
            else:
                entries.append((name, mode, data))

    for name, stem in NEW_ART:
        path = ART / f"{stem}.png"
        if not path.exists():
            sys.exit(f"{path.relative_to(ROOT)} is missing")
        w, h = Image.open(path).size
        art = span4(read_png(path, w, h, palette, warnings))
        drawn_images.append((name, [1, 3, 0] + art))

    if exported:
        print(f"exported {exported} PNGs to {ART.relative_to(ROOT)}/")

    lines = [
        "#pragma once",
        "",
        "// GENERATED by scripts/make_colour_art.py from Images/ - do not edit.",
        "//",
        "// The palette, the enemies' colours and the 16-colour versions of the",
        "// images (see src/platform/Platform.h). Included once, by the sketch,",
        "// after src/images/Images.h.",
        "",
        '#include "../platform/Platform.h"',
        "",
        "extern const uint16_t LR_Palette[16] = {",
        "    " + ", ".join(f"0x{rgb565(c):04X}" for c in palette) + ",",
        "};",
        "",
        "extern const uint8_t LR_EnemyRemap[16] = { " + ", ".join(str(r) for r in remap) + " };",
        "",
    ]
    total = 0
    for name, mode, data in entries:
        lines.append(f"static const uint8_t LR_Colour_{name}_{mode}[{len(data)}] PROGMEM = {{")
        for i in range(0, len(data), 20):
            lines.append("    " + ", ".join(str(v) for v in data[i:i + 20]) + ",")
        lines += ["};", ""]
        total += len(data) + 12
    lines.append("extern const CH::ColourImage LR_ColourImages[] = {")
    if entries:
        for name, mode, _ in entries:
            lines.append(f"    {{ {name}, CH::DrawMode::{mode}, LR_Colour_{name}_{mode} }},")
    else:
        lines.append("    { nullptr, CH::DrawMode::Overwrite, nullptr },     // (none yet)")
    lines += ["};", "", f"extern const uint8_t LR_ColourImageCount = {len(entries)};", ""]

    write_if_changed(OUT, "\n".join(lines))

    # The images drawn with chGame.drawImage(), under their own names.
    lines = [
        "#pragma once",
        "",
        "// GENERATED by scripts/make_colour_art.py from Images/ - do not edit.",
        "//",
        "// The images the game draws with chGame.drawImage() (the men, the enemies,",
        "// menus, messages and arrows), in colour, from their PNGs: a frame count,",
        "// each frame's offset (two bytes, low first), then CHGame span4 frames.",
        "// Included by src/images/Images.h. (Their one-bit originals are in",
        "// OneBitOriginals.h, for reference.)",
        "",
    ]
    drawn_total = 0
    for name, data in drawn_images:
        lines.append(f"const uint8_t PROGMEM {name}[{len(data)}] = {{")
        for i in range(0, len(data), 20):
            lines.append("    " + ", ".join(str(v) for v in data[i:i + 20]) + ",")
        lines += ["};", ""]
        drawn_total += len(data)
    write_if_changed(DRAWN, "\n".join(lines))

    # The images whose one-bit data is no longer needed.
    drawn = {}
    for name, mode, _, _ in MANIFEST:
        drawn.setdefault(name, set()).add(mode)
    have = {}
    for name, mode, _ in entries:
        have.setdefault(name, set()).add(mode)
    replaced = [n for n in STRIPPABLE if have.get(n) == drawn[n]]
    resized = [n for n in RESIZABLE if n in replaced]
    write_if_changed(REPLACED, "\n".join([
        "#pragma once",
        "",
        "// GENERATED by scripts/make_colour_art.py - do not edit.",
        "//",
        "// Images drawn only from their colour versions: Images.h keeps just their size.",
        "",
        *[f"#define LR_COLOUR_{n}" for n in replaced],
        *[f"#define LR_COLOUR_{n}_HEIGHT {sizes[n]}" for n in resized],
        "",
    ]))
    saved = sum(len(images[n]) - 2 for n in replaced)
    for w in warnings:
        print("warning:", w)
    print(f"{OUT.relative_to(ROOT)}: {len(entries)} images in colour, {total} bytes of flash"
          + (f", less {saved} of one-bit data no longer needed ({', '.join(replaced)})" if replaced else ""))
    for name, mode, data in entries:
        print(f"  {name} ({mode.lower()}): {len(data)} bytes")
    print(f"{DRAWN.relative_to(ROOT)}: {len(drawn_images)} images drawn with chGame.drawImage(), "
          f"{drawn_total} bytes of flash")
    print("Rebuild the sketch. Keep the IDE's \"Sketch uses\" figure at most 50,176 bytes:")
    print("above that, CHGame keeps only one of its two save pages (and none above 50,432).")


def write_if_changed(path, text):
    if not path.exists() or path.read_text() != text:
        path.write_text(text)


if __name__ == "__main__":
    main()
