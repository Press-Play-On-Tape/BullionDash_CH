#!/usr/bin/env python3
"""Build src/levels/LevelData.cpp from fxdata/fxdata.txt.

On the Arduboy FX the levels lived on the FX flash chip, built by fx-data.py
from fxdata/fxdata.txt. On CHGame they are compiled into the sketch's own
flash instead, so they are compressed: raw, the 155 levels are 29,889 bytes.

Each level is range coded (src/levels/LevelCoder.h decodes it), on its own:
  - the header bytes (player, enemies, escape ladder, reentry points: all
    0 - 27) with one frequency table;
  - then the 28 x 16 tiles, row by row, each with a frequency table chosen
    by the tile above it and the tile to its left: ladders run down, bricks
    run across, and most of a level is the same as next to it.
The tables are made from the levels themselves (8-bit, adding up to 256).
A level decodes to its header, ENCRYPTION_TYPE_GRID and the 14 x 16 bytes of
tiles, which Level::loadLevel() reads as it always has. The game still seeks
to the FX addresses in fxdata/fxdata.h (level0 ... level154).

Each level's code is cut as short as decoding allows: the decoder reads a few
bytes past the end, which are the next level's (after the last, 4 zeros).

    python3 scripts/make_level_data.py

Checks that every levelN address in fxdata/fxdata.h matches the data, and
decodes every level again to check the coding: in Python, as LevelCoder.h
does, and with LevelCoder.h itself when a C++ compiler (c++) is to hand.
"""
import collections
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parent.parent
txt = re.sub(r"//[^\n]*", "", (root / "fxdata/fxdata.txt").read_text())

COLUMNS, ROWS = 28, 16
HEADER_SYMBOLS, TILE_TYPES, EDGE = 28, 7, 7
MAX_ENEMIES, MAX_LADDER, REENTRY_POINTS = 6, 19, 4
GRID, RLE_ROW, RLE_COL = 2, 0, 1

levels = []                                     # (name, FX address, bytes)
address = 0
for name, body in re.findall(r"uint8_t\s+(\w+)\[\]\s*=\s*\{(.*?)\};", txt, re.S):
    data = bytes(int(v, 16) for v in re.findall(r"0x[0-9A-Fa-f]+", body))
    levels.append((name, address, data))
    address += len(data)
raw_size = address

header_h = (root / "fxdata/fxdata.h").read_text()
addresses = {name: a for name, a, _ in levels}
for name, value in re.findall(r"constexpr uint24_t (level\d+) = (0x[0-9A-Fa-f]+)", header_h):
    if addresses.get(name) != int(value, 16):
        sys.exit(f"fxdata/fxdata.h: {name} is {value}, but the data puts it at {addresses.get(name)}: "
                 "rebuild fxdata.h with fx-data.py")


# --- Each level as its header and its tiles ----------------------------------

def parse(name, data):
    """The header bytes and the 16 rows of 28 tiles, as Level::loadLevel() reads them."""
    i = 2
    enemies = data[i]
    i += 1 + 2 * enemies
    ladder = data[i]
    i += 1 + 2 * ladder + 2 * REENTRY_POINTS
    head, layout, body = data[:i], data[i], data[i + 1:]
    if enemies > MAX_ENEMIES or ladder > MAX_LADDER:
        sys.exit(f"{name}: {enemies} enemies and {ladder} ladder points: at most {MAX_ENEMIES} and {MAX_LADDER}")
    if max(head) >= HEADER_SYMBOLS:
        sys.exit(f"{name}: header bytes must be below {HEADER_SYMBOLS}")
    tiles = [[0] * COLUMNS for _ in range(ROWS)]
    if layout == GRID:
        for y in range(ROWS):
            for x in range(COLUMNS // 2):
                b = body[y * COLUMNS // 2 + x]
                tiles[y][2 * x], tiles[y][2 * x + 1] = b >> 4, b & 15
        used = COLUMNS // 2 * ROWS
    elif layout in (RLE_ROW, RLE_COL):
        used = cursor = 0
        while body[used] & 0x1F:
            block, run = body[used] >> 5, body[used] & 0x1F
            used += 1
            for _ in range(run):
                y, x = divmod(cursor, COLUMNS) if layout == RLE_ROW else (cursor % ROWS, cursor // ROWS)
                tiles[y][x] = block
                cursor += 1
        used += 1
    else:
        sys.exit(f"{name}: layout {layout}?")
    if used != len(body):
        sys.exit(f"{name}: {len(body) - used} bytes after the tiles")
    if max(max(r) for r in tiles) >= TILE_TYPES:
        sys.exit(f"{name}: tiles must be below {TILE_TYPES}")
    return head, tiles


def expected(head, tiles):
    """What the level decodes to: its header, GRID, then the tiles two to a byte."""
    return bytes(head) + bytes([GRID]) + bytes((r[x] << 4) | r[x + 1] for r in tiles for x in range(0, COLUMNS, 2))


def context(tiles, y, x):
    return (tiles[y - 1][x] if y else EDGE) * 8 + (tiles[y][x - 1] if x else EDGE)


parsed = [parse(name, data) for name, _, data in levels]


# --- The frequency tables ------------------------------------------------------

def table(counts, symbols):
    """8-bit frequencies adding up to 256, at least 1 for every symbol used."""
    n = sum(counts.values())
    if not n:
        return [0] * symbols
    used = [s for s in range(symbols) if counts[s]]
    f = [max(1, round(counts[s] * 256 / n)) if counts[s] else 0 for s in range(symbols)]
    while sum(f) > 256:
        f[max((s for s in used if f[s] > 1), key=lambda s: f[s])] -= 1
    while sum(f) < 256:
        f[max(used, key=lambda s: counts[s] / f[s])] += 1
    if 256 in f:                                # only one symbol: it can have 255 of 256
        s = f.index(256)
        f[s] = 255
        f[(s + 1) % symbols] = 1
    return f


header_counts = collections.Counter(b for head, _ in parsed for b in head)
tile_counts = [collections.Counter() for _ in range(64)]
for _, tiles in parsed:
    for y in range(ROWS):
        for x in range(COLUMNS):
            tile_counts[context(tiles, y, x)][tiles[y][x]] += 1
header_model = table(header_counts, HEADER_SYMBOLS)
tile_model = [table(c, TILE_TYPES) for c in tile_counts]


# --- The range coder, and its decoder (as LevelCoder.h) -----------------------------

def encode(head, tiles):
    low, rng, cache, pending, out = 0, 0xFFFFFFFF, 0, 1, bytearray()

    def shift():
        nonlocal low, cache, pending
        if low < 0xFF000000 or low >= 1 << 32:
            carry, byte = low >> 32, cache
            while pending:
                out.append((byte + carry) & 0xFF)
                byte, pending = 0xFF, pending - 1
            cache = (low >> 24) & 0xFF
        pending += 1
        low = (low & 0x00FFFFFF) << 8

    def put(freq, s):
        nonlocal low, rng
        r = rng >> 8
        low += r * sum(freq[:s])
        rng = r * freq[s]
        while rng < 1 << 24:
            rng <<= 8
            shift()

    for b in head:
        put(header_model, b)
    for y in range(ROWS):
        for x in range(COLUMNS):
            put(tile_model[context(tiles, y, x)], tiles[y][x])
    for _ in range(5):
        shift()
    assert out[0] == 0
    return bytes(out[1:])


def decode(data, at):
    """LevelCoder::decode(), byte for byte: data[at:] onwards, reading past the end as zeros."""
    pos = at

    def byte():
        nonlocal pos
        pos += 1
        return data[pos - 1] if pos - 1 < len(data) else 0

    rng, code = 0xFFFFFFFF, 0
    for _ in range(4):
        code = (code << 8) | byte()

    def get(freq, symbols):
        nonlocal rng, code
        r = rng >> 8
        v = min(code // r, 255)
        s = cum = 0
        while s + 1 < symbols and cum + freq[s] <= v:
            cum += freq[s]
            s += 1
        code = (code - r * cum) & 0xFFFFFFFF
        rng = r * freq[s]
        while rng and rng < 1 << 24:
            rng <<= 8
            code = ((code << 8) | byte()) & 0xFFFFFFFF
        return s

    out = bytearray()

    def head(count):
        for _ in range(count):
            out.append(get(header_model, HEADER_SYMBOLS))

    head(2)
    head(1)
    head(2 * min(out[-1], MAX_ENEMIES))
    head(1)
    head(2 * min(out[-1], MAX_LADDER))
    head(2 * REENTRY_POINTS)
    out.append(GRID)
    row = [0] * COLUMNS
    for y in range(ROWS):
        for x in range(COLUMNS):
            above, left = (row[x] if y else EDGE), (row[x - 1] if x else EDGE)
            row[x] = get(tile_model[above * 8 + left], TILE_TYPES)
            if x & 1:
                out.append((row[x - 1] << 4) | row[x])
    return bytes(out)


# --- Code the levels, the last first, each cut as short as it will go ------------

codes = [b""] * len(levels)
after = bytes(4)                                # the coded levels that follow: at the end, 4 bytes of padding
for i in range(len(levels) - 1, -1, -1):
    want = expected(*parsed[i])
    full = encode(*parsed[i])
    if decode(full + after, 0) != want:
        sys.exit(f"{levels[i][0]} does not decode to its own bytes")
    cut = full
    while len(cut) > 1 and decode(cut[:-1] + after, 0) == want:
        cut = cut[:-1]
    codes[i] = cut
    after = cut + after

coded = after
index = []                                      # (FX address, offset in the coded data)
offset = 0
for (_, addr, _), c in zip(levels, codes):
    index.append((addr, offset))
    offset += len(c)
if raw_size > 0xFFFF or len(coded) > 0xFFFF:
    sys.exit("the index holds 16-bit offsets")

for (name, _, _), (_, at), p in zip(levels, index, parsed):
    if decode(coded, at) != expected(*p):
        sys.exit(f"{name} does not decode to its own bytes")


# --- Write it --------------------------------------------------------------------

def rows(values, fmt, per_row):
    return ["    " + ", ".join(fmt.format(v) for v in values[i:i + per_row]) + ","
            for i in range(0, len(values), per_row)]


lines = [
    "// GENERATED by scripts/make_level_data.py from fxdata/fxdata.txt - do not edit.",
    "//",
    "// The Arduboy FX data (the levels), range coded, in flash: see",
    "// src/levels/LevelCoder.h and scripts/make_level_data.py.",
    f"// {len(levels)} levels, {raw_size} bytes, coded in {len(coded)}.",
    "",
    "#include <stdint.h>",
    "",
    f"extern const uint8_t LR_LevelCount = {len(levels)};",
    "",
    "// Header bytes 0 - 27.",
    f"extern const uint8_t LR_HeaderModel[{HEADER_SYMBOLS}] = {{",
    *rows(header_model, "{}", 16),
    "};",
    "",
    "// Tiles 0 - 6, by the tile above (7: the edge) * 8 + the tile to the left.",
    f"extern const uint8_t LR_TileModel[64 * {TILE_TYPES}] = {{",
    *rows([v for t in tile_model for v in t], "{}", TILE_TYPES * 2),
    "};",
    "",
    "// Each level's FX address, and where its code starts in LR_LevelData.",
    f"extern const uint16_t LR_LevelIndex[{len(levels)}][2] = {{",
    *rows([f"{{ 0x{a:04X}, 0x{o:04X} }}" for a, o in index], "{}", 6),
    "};",
    "",
    f"extern const uint8_t LR_LevelData[{len(coded)}] = {{",
    *rows(list(coded), "0x{:02X}", 16),
    "};",
    "",
]

out = root / "src/levels/LevelData.cpp"
out.write_text("\n".join(lines))


# --- Check with LevelCoder.h itself, if there is a compiler ------------------------

cxx = shutil.which("c++")
if cxx:
    with tempfile.TemporaryDirectory() as tmp:
        test = Path(tmp) / "check.cpp"
        test.write_text(f"""
#include <stdio.h>
#include "{root / 'src/levels/LevelCoder.h'}"
extern const uint8_t LR_LevelCount, LR_HeaderModel[], LR_TileModel[], LR_LevelData[];
extern const uint16_t LR_LevelIndex[][2];
int main() {{
    uint8_t buf[LevelCoder::MaxBytes];
    for (int i = 0; i < LR_LevelCount; i++) {{
        uint16_t n = LevelCoder::decode(LR_LevelData + LR_LevelIndex[i][1], LR_HeaderModel, LR_TileModel, buf);
        for (int k = 0; k < n; k++) printf("%02x", buf[k]);
        printf("\\n");
    }}
}}
""")
        exe = Path(tmp) / "check"
        subprocess.run([cxx, "-std=c++11", "-O1", "-o", str(exe), str(test), str(out)], check=True)
        got = subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout.split()
    for (name, _, _), p, g in zip(levels, parsed, got):
        if bytes.fromhex(g) != expected(*p):
            sys.exit(f"{name}: LevelCoder.h decodes it wrongly")
    checked = "checked in Python and with LevelCoder.h"
else:
    checked = "checked in Python (no c++ to check LevelCoder.h)"

total = len(coded) + len(header_model) + 64 * TILE_TYPES + 4 * len(levels)
print(f"{out.relative_to(root)}: {len(levels)} levels, {raw_size} bytes coded in {len(coded)} "
      f"({total} with the tables); {checked}")
