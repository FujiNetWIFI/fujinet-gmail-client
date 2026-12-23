#!/usr/bin/env python3
"""mklogo.py [--preview DIR] -- Gmail's mark for the Challenger 1P:
src/osic1p/art.c (both layouts: OSI_LAYOUT picks), and previews (Pillow,
and the character ROM: FujiNet Go OSI's tools/roms/chgsup2.u41, or
OSI_CHARGEN). The build uses the committed art.c: run this by hand after
changing the mark.

The C1P's screen is its character ROM's glyphs, a nibble of the 630
board's colour a cell: bit 0 inverts the cell, bits 3-1 are blue, green and
red. The 630 draws a lit dot in the full colour and an unlit one in a dim
version of it (colour 0 is white on black): a cell holds one hue at two
levels (fujinet-weather's osic1p/tools/mkicons_osi.py).

The mark is Gmail's M: the left stroke blue, the right green, the V red,
its two upper corners dark red and yellow. It is drawn as shapes on a
4:3 box, fitted to the cells at the shape of the layout's cells (a TV shows
24 x 24 and 48 x 12 cells on the same 4:3: a cell is 4/3 as wide as tall in
the one, 1/3 in the other). Each cell takes the hue with the most dots in
it, and the glyph (blocks, halves, quarters, triangles) nearest that hue's
dots, or, in colour, the nearest glyph inverted. Without colour the cell
takes the glyph nearest all the mark's dots.

  logo: the flat screens' (24 x 24: 6 x 6 cells; 48 x 12: 12 x 3)
  mark: the app bar's (24 x 24: 2 x 2, beside both header rows; 48 x 12:
        4 x 1, by hand)
"""
import os
import sys
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT_C = os.path.join(ROOT, "src", "osic1p", "art.c")
CHARGEN = os.environ.get("OSI_CHARGEN", os.path.expanduser(
    "~/Workspace/fujinet-go-osi-desktop/tools/roms/chgsup2.u41"))

# hue -> the 630's nibble (bits 3-1)
NIBBLE = {"R": 0x02, "G": 0x04, "Y": 0x06, "B": 0x08}
# the shapes' colours, and the hue each is shown in (dark red is red)
SHAPE_HUE = {"blue": "B", "red": "R", "dred": "R", "green": "G", "yellow": "Y"}
RGB = {"R": (254, 0, 0), "G": (0, 254, 0), "Y": (254, 254, 0), "B": (0, 0, 254)}
DIM = 118 / 254

# The glyphs a cell may take: blank, full, halves, quarters, triangles;
# the mark (few dots for an M) its strokes and diagonals too
CANDIDATES = [0x20, 0xA1, 0x9A, 0x9B, 0x9C, 0x9D, 0xA5, 0xA6, 0xA7, 0xA8,
              0xAF, 0xB0, 0xB1, 0xB2]
STROKES = list(range(0x88, 0x90)) + [0x92, 0x93, 0x98, 0x99, 0xBD, 0xBE, 0xBF,
                                     0xC1, 0xC7, 0xC8, 0xC9, 0xCA]

# The mark on a 256 x 193 box (the logo's own: its five shapes, the curves
# of their corners cut straight), later on top
BOX_W, BOX_H = 256, 193
SHAPES = [
    ("dred", [(0, 20), (20, 2), (42, 5), (58, 17.5), (58, 93), (0, 49.5)]),
    ("blue", [(0, 49.5), (58, 93), (58, 193), (17, 193), (0, 175)]),
    ("red", [(58, 17.5), (128, 69.9), (197.8, 17.5), (197.8, 93), (128, 145.5), (58, 93)]),
    ("yellow", [(197.8, 17.5), (214, 5), (236, 2), (256, 20), (256, 49.5), (197.8, 93)]),
    ("green", [(197.8, 93), (256, 49.5), (256, 175), (239, 193), (197.8, 193)]),
]

SIZES = {24: {"logo": (6, 6), "mark": (2, 2)},
         48: {"logo": (12, 3), "mark": (4, 1)}}
CELL_ASPECT = {24: 4 / 3, 48: 1 / 3}     # a cell's width over its height
# In colour, a cell's glyph: the glyph nearest the dots of the cell's hue
# alone (the logo: Gmail's colours), or the M's outline in the page's own
# colours (the mark: a cell or two of colour can't keep the M's shape, the
# unlit dots being the colour's dim shade, not the page)
OUTLINE = {"logo": False, "mark": True}
PAGE = 0xFF                     # (art_draw: the page's colour, COL(R_PAGE))
# Drawn by hand: 48 x 12's mark, four cells of 8 x 8 dots, is too few for
# the fit; the left half, \ / and the right half make an M
HAND = {(48, "mark"): (0x9C, 0xBE, 0xBD, 0x9D)}


def load_rom():
    try:
        return open(CHARGEN, "rb").read()
    except OSError:
        sys.exit("mklogo: no character ROM %s (OSI_CHARGEN)" % CHARGEN)


def glyph_bits(rom, code):
    return [[(rom[code * 8 + row] >> (7 - col)) & 1 for col in range(8)] for row in range(8)]


def render(cols, rows, aspect):
    """The mark at 8 x 8 dots a cell: a dot -> the shape on it (or None)."""
    width, height = cols * 8, rows * 8
    # scale the box into the cells, at the cells' shape
    box_w, box_h = cols * aspect, rows          # in cell heights
    scale = min(box_w / BOX_W, box_h / BOX_H)
    off_x = (box_w - BOX_W * scale) / 2
    off_y = (box_h - BOX_H * scale) / 2
    over = 4                                    # supersampling
    img = Image.new("L", (width * over, height * over), 0)
    drw = ImageDraw.Draw(img)
    for index, (_name, poly) in enumerate(SHAPES, start=1):
        pts = [((off_x + px_x * scale) / aspect * 8 * over, (off_y + px_y * scale) * 8 * over)
               for px_x, px_y in poly]
        drw.polygon(pts, fill=index)
    dots = []
    for row in range(height):
        line = []
        for col in range(width):
            counts = {}
            for sub_y in range(over):
                for sub_x in range(over):
                    val = img.getpixel((col * over + sub_x, row * over + sub_y))
                    counts[val] = counts.get(val, 0) + 1
            best = max(counts, key=counts.get)
            line.append(SHAPES[best - 1][0] if best else None)
        dots.append(line)
    return dots


def fit(rom, dots, cols, rows, outline):
    glyphs, colors, mono = [], [], []
    bits = {code: glyph_bits(rom, code)
            for code in CANDIDATES + (STROKES if outline else [])}
    for row in range(rows):
        for col in range(cols):
            cell = [[dots[row * 8 + dot_y][col * 8 + dot_x] for dot_x in range(8)]
                    for dot_y in range(8)]
            hues = {}
            for line in cell:
                for name in line:
                    if name:
                        hue = SHAPE_HUE[name]
                        hues[hue] = hues.get(hue, 0) + 1
            any_mask = [[1 if name else 0 for name in line] for line in cell]
            mono.append(nearest(bits, any_mask, False)[0])
            if not hues:
                glyphs.append(0x20)
                colors.append(PAGE)
                continue
            hue = max(hues, key=hues.get)
            if outline:
                # the M's own outline, in the page's colours (PAGE: ui.c's)
                glyphs.append(mono[-1])
                colors.append(PAGE)
                continue
            mask = [[1 if name and SHAPE_HUE[name] == hue else 0 for name in line] for line in cell]
            code, inv = nearest(bits, mask, True)
            glyphs.append(code)
            colors.append(NIBBLE[hue] | inv)
    return glyphs, colors, mono


def nearest(bits, mask, may_invert):
    best = None
    for code, glyph in bits.items():
        for inv in ((0, 1) if may_invert else (0,)):
            miss = sum((glyph[dot_y][dot_x] ^ inv) != mask[dot_y][dot_x]
                       for dot_y in range(8) for dot_x in range(8))
            if best is None or miss < best[0]:
                best = (miss, code, inv)
    return best[1], best[2]


def preview(rom, glyphs, colors, cols, rows, aspect, color, path, page_white):
    scale = 6
    cell_w, cell_h = int(8 * scale * aspect), 8 * scale
    pad = 2
    img = Image.new("RGB", ((cols + 2 * pad) * cell_w, (rows + 2 * pad) * cell_h),
                    (254, 254, 254) if color and page_white else (0, 0, 0))
    drw = ImageDraw.Draw(img)
    for row in range(rows):
        for col in range(cols):
            idx = row * cols + col
            code = glyphs[idx]
            nib = colors[idx] if color else 0
            if nib == PAGE:
                nib = 0x01 if page_white else 0x00
            rgb = (nib >> 1) & 7
            inv = nib & 1
            if not color:
                inv = 0
            if rgb == 0:
                bright, dim = (254, 254, 254), (0, 0, 0)
            else:
                full = [254 if rgb & (1 << gun) else 0 for gun in range(3)]
                bright = tuple(full)
                dim = tuple(int(level * DIM) for level in full)
            lit_rgb, unlit_rgb = (dim, bright) if inv else (bright, dim)
            for dot_y in range(8):
                for dot_x in range(8):
                    lit = (rom[code * 8 + dot_y] >> (7 - dot_x)) & 1
                    pix_x = (col + pad) * cell_w + dot_x * cell_w // 8
                    pix_y = (row + pad) * cell_h + dot_y * cell_h // 8
                    drw.rectangle([pix_x, pix_y, pix_x + cell_w // 8, pix_y + cell_h // 8 - 1],
                                  fill=lit_rgb if lit else unlit_rgb)
    img.save(path)


def c_array(name, values, cols):
    lines = []
    for start in range(0, len(values), cols):
        lines.append("    " + ", ".join("0x%02X" % value for value in values[start:start + cols]))
    return "static const uint8_t %s[%d] = {\n%s\n};\n" % (name, len(values), ",\n".join(lines))


def main():
    rom = load_rom()
    prev_dir = None
    if len(sys.argv) > 2 and sys.argv[1] == "--preview":
        prev_dir = sys.argv[2]
        os.makedirs(prev_dir, exist_ok=True)
    parts = {}
    for layout in (24, 48):
        aspect = CELL_ASPECT[layout]
        for what, (cols, rows) in SIZES[layout].items():
            if (layout, what) in HAND:
                glyphs = mono = list(HAND[(layout, what)])
                colors = [PAGE] * len(glyphs)
            else:
                dots = render(cols, rows, aspect)
                glyphs, colors, mono = fit(rom, dots, cols, rows, OUTLINE[what])
            parts[(layout, what)] = (cols, rows, glyphs, colors, mono)
            if prev_dir:
                preview(rom, glyphs, colors, cols, rows, aspect, 1,
                        os.path.join(prev_dir, "%s-%d-colour.png" % (what, layout)), True)
                preview(rom, mono, colors, cols, rows, aspect, 0,
                        os.path.join(prev_dir, "%s-%d-mono.png" % (what, layout)), True)

    out = ['/* art.c -- Gmail\'s mark for the Challenger 1P, made by tools/osi/mklogo.py\n'
           '   (do not edit: run that). The app bar\'s rides with the list\'s overlay. */\n',
           '#include "../gmail.h"\n#include "platform.h"\n']
    for layout in (24, 48):
        out.append("\n#if%s\n" % (" OSI_LAYOUT == 48" if layout == 48 else " OSI_LAYOUT != 48"))
        for what in ("mark", "logo"):
            cols, rows, glyphs, colors, mono = parts[(layout, what)]
            if what == "mark":
                out.append('#pragma rodata-name (push, "OVERLAY1")\n')
            out.append(c_array("%s_glyphs" % what, glyphs, cols))
            out.append(c_array("%s_colors" % what, colors, cols))
            out.append(c_array("%s_mono" % what, mono, cols))
            out.append("const struct art art_%s = { %d, %d, %s_glyphs, %s_colors, %s_mono };\n"
                       % (what, rows, cols, what, what, what))
            if what == "mark":
                out.append("#pragma rodata-name (pop)\n")
        out.append("#endif\n")
    open(OUT_C, "w").write("".join(out))
    print("mklogo: wrote %s" % OUT_C)


if __name__ == "__main__":
    main()
