"""2026-12-05 Digit fonts for the reading clock's big time digits, 11 x 17 pixels each.

Draws the digits 0 to 9 of a few installed fonts onto the 11 x 17 grid and writes
  2026-12-04_reading_clock/digit_fonts.h      the bitmaps for the firmware
  ../images/2026-12-05_digit_fonts_preview.png  every font, as the panel would show it

A pixel is lit when the glyph covers at least COVER of it (SS x SS samples per pixel).
Each digit is fitted top to bottom to all 17 rows by itself: round digits overshoot the
flat ones by a few percent in the font, which at this size only leaves half-covered rows
and stray pixels. Across, all ten share one scale and each is centered in its 11 columns. "Segment" is not from a font file: it is drawn here as a classic LED seven-segment digit,
full-length bars with pointed ends that merge where they meet. Font 0 on the clock is the blocky seven-segment one
drawn by the firmware itself; it is drawn here too, for the preview only.

Run: python3 2026-12-05_build_digit_fonts.py
"""
import os
import sys

import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.font_manager import FontProperties
from matplotlib.path import Path
from matplotlib.textpath import TextPath

W, H = 11, 17                   # pixels per digit
SS = 8                          # samples per pixel side
FONT_DIR = "/System/Library/Fonts/Supplemental/"
# name on the page, font file, COVER (fraction of a pixel the glyph must fill to light it), and whether to
# trim sideways spurs: a lit pixel with nothing lit above or below it and only one lit pixel beside it.
# Round bowls leave those at their widest row. Not done for the serif face, where they are the serif tips.
FONTS = [
    ("Serif", "Times New Roman Bold.ttf", 0.45, False),
    ("Round", "Arial Rounded Bold.ttf", 0.50, True),
]
# Digits redrawn by hand, replacing what the rasterizer gives: (font name, digit) -> 17 rows of 11, '#' lit.
# Serif 5 (Justin, 2026-12-05): the top of the bowl came out as a 5 row diagonal running down to the right
# ("where the flat bar goes diagonally down ... not such a raucous angle"); here it is a flat 2 row bar
# that turns into the bowl in one step.
# Same day: the upright on the left stepped sideways twice on its way down; he asked to see it "straight up
# and down", then "all the way to the left": it is column 0 from the top row to the bar, and the flag
# and the bar reach left to meet it. Last, he had the flag's right end cut to a straight diagonal, one pixel
# shorter on each row going down. The rows below are his own, drawn in the pixel painter the same evening:
# top left corner pixel off, upright two columns wide.
OVERRIDE = {
    ("Serif", 5): [
        ".##########",
        "##########.",
        "#########..",
        "##.........",
        "##.........",
        "##.........",
        "########...",
        "##########.",
        ".....######",
        ".......####",
        "........###",
        "........###",
        "........###",
        ".........##",
        "####....##.",
        "#####..##..",
        ".######....",
    ],
    # Serif 4 (Justin, 2026-12-07, drawn in the pixel painter): the stem is 3 columns wide all the way down;
    # the rasterizer widened it by one pixel to the right just above and just below the crossbar.
    ("Serif", 4): [
        ".......##..",
        ".......##..",
        "......###..",
        ".....####..",
        ".....####..",
        "....#.###..",
        "...#..###..",
        "..##..###..",
        "..#...###..",
        ".#....###..",
        "##....###..",
        "###########",
        "###########",
        "......###..",
        "......###..",
        "......###..",
        "......###..",
    ],
}
SEGMENT_EXT = 1                 # see segment(): 1 is Justin's pick; 2 gives the full-length bars he compared it with
SEG = [0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F]   # as in the firmware
HERE = os.path.dirname(os.path.abspath(__file__))
OUT_H = os.path.join(HERE, "2026-12-04_reading_clock", "digit_fonts.h")
OUT_PNG = os.path.join(HERE, "..", "images", "2026-12-05_digit_fonts_preview.png")


def blocky(d, w=W, h=H, t=3):
    """the firmware's seven-segment digit"""
    mid, s = (h - t) // 2, SEG[d]
    out = np.zeros((h, w), bool)
    for y in range(h):
        for x in range(w):
            out[y, x] = bool((s & 1 and y < t) or (s & 8 and y >= h - t) or (s & 64 and mid <= y < mid + t) or
                             (s & 32 and x < t and y < mid + t) or (s & 2 and x >= w - t and y < mid + t) or
                             (s & 16 and x < t and y >= mid) or (s & 4 and x >= w - t and y >= mid))
    return out


def segment(d, ext):
    """Classic LED seven-segment digit (d = 10: dash): each segment a 3 pixel thick bar with pointed ends.
    ext is how many pixels each end, sides and point alike, runs past the first design, in which lit
    neighbors only touched corner to corner (the points met along a 45 degree line).
      ext = 1: neighbors share a 2 pixel diagonal and merge, a 3 pixel notch stays dark at each joint
      ext = 2: bars run the full width or half height of the digit and overlap solidly; only the outermost
               corner pixel of each joint stays dark, close to the Blocky font
    Justin, 2026-12-05: found the first design, and then a 1 pixel longer point alone, not merged enough;
    asked for ext = 2, then for ext = 1 to compare on the panel, and chose ext = 1 ("the right look")."""
    out = np.zeros((H, W), bool)
    s = SEG[d] if d < 10 else 0x40
    e = ext
    for bit, y in ((1, 1), (64, 8), (8, 15)):               # a, g, d: bars across, middle row y
        if s & bit:
            out[y, 2 - e:9 + e] = True                      # the middle row, point to point
            out[y - 1, 3 - e:8 + e] = True                  # the two side rows, one pixel shorter at each end
            out[y + 1, 3 - e:8 + e] = True
    for bit, x, y0 in ((32, 1, 2), (2, 9, 2), (16, 1, 9), (4, 9, 9)):   # f, b, e, c: bars down, middle column x
        if s & bit:
            out[y0 - e:y0 + 6 + e, x] = True                # the middle column
            out[y0 + 1 - e:y0 + 5 + e, x - 1] = True        # the two side columns
            out[y0 + 1 - e:y0 + 5 + e, x + 1] = True
    return out


def trim_spurs(bm):
    p = np.pad(bm, 1)
    up, down, left, right = p[:-2, 1:-1], p[2:, 1:-1], p[1:-1, :-2], p[1:-1, 2:]
    spur = bm & ~up & ~down & (left ^ right)
    return bm & ~spur


def rasterize(font_file, cover, trim):
    path = os.path.join(FONT_DIR, font_file)
    if not os.path.exists(path):
        sys.exit(f"ERROR: font file not found: {path}")
    prop = FontProperties(fname=path)
    glyphs = [TextPath((0, 0), str(d), size=100, prop=prop) for d in range(10)]
    boxes = [g.get_extents() for g in glyphs]
    wmax = max(b.width for b in boxes)
    sy_all = H / max(b.height for b in boxes)
    sx = min(sy_all, W / wmax)              # same scale across, unless the widest digit would not fit
    if sx < sy_all:
        print(f"  {font_file}: squeezed across to {sx / sy_all:.2f} of its natural width to fit {W} columns")
    # sample points: SS x SS per pixel, y measured down from the top row
    u = (np.arange(W * SS) + 0.5) / SS
    v = (np.arange(H * SS) + 0.5) / SS
    uu, vv = np.meshgrid(u, v)
    out = []
    for g, b in zip(glyphs, boxes):
        x_off = (W - b.width * sx) / 2      # centered in the box
        sy = H / b.height                   # this digit's own top and bottom on rows 0 and 16
        gx = (uu - x_off) / sx + b.x0
        gy = b.y1 - vv / sy
        # even-odd fill over the glyph's sub-paths, so the holes in 0, 4, 6, 8, 9 stay open
        inside = np.zeros(uu.size, bool)
        pts = np.column_stack([gx.ravel(), gy.ravel()])
        for poly in g.to_polygons(closed_only=True):
            inside ^= Path(poly).contains_points(pts)
        frac = inside.reshape(H, SS, W, SS).mean(axis=(1, 3))
        bm = frac >= cover
        out.append(trim_spurs(bm) if trim else bm)
    return out


def main():
    # every font: digits 0 to 9, then the dash shown while there is no time (index 10)
    bar = np.zeros((H, W), bool)
    bar[7:10, :] = True                     # the blocky dash, also used by the two outline fonts
    fonts = [("Blocky", [blocky(d) for d in range(10)] + [bar])]
    for name, font_file, cover, trim in FONTS:
        digits = rasterize(font_file, cover, trim)
        for (fname, d), rows in OVERRIDE.items():
            if fname == name:
                if len(rows) != H or any(len(r) != W or set(r) - set("#.") for r in rows):
                    sys.exit(f"ERROR: OVERRIDE {fname} {d} must be {H} rows of {W} characters, '#' or '.'")
                digits[d] = np.array([[c == "#" for c in r] for r in rows])
        fonts.append((name, digits + [bar]))
    fonts.append(("Segment", [segment(d, SEGMENT_EXT) for d in range(11)]))

    # header: fonts 1.. only (font 0 is drawn by the firmware), one uint16_t per row, bit 10 = left column
    lines = ["// Written by 2026-12-05_build_digit_fonts.py. Do not edit by hand.",
             f"// Big time digits, {W} x {H}: [font - 1][digit][row], bit {W - 1} is the left column.",
             f"const int N_BITMAP_FONT = {len(fonts) - 1};",
             "// Digit index 10 is the dash.",
             f"const uint16_t DIGIT_FONT[N_BITMAP_FONT][11][{H}] = {{"]
    for name, digits in fonts[1:]:
        lines.append(f"  {{  // {name}")
        for d, bm in enumerate(digits):
            if bm.shape != (H, W):
                sys.exit(f"ERROR: {name} digit {d} has shape {bm.shape}, expected {(H, W)}")
            rows = [sum(int(bm[y, x]) << (W - 1 - x) for x in range(W)) for y in range(H)]
            lines.append("    {" + ", ".join(f"0x{r:03X}" for r in rows) + "},  // " + (str(d) if d < 10 else "dash"))
        lines.append("  },")
    lines.append("};")
    with open(OUT_H, "w") as f:
        f.write("\n".join(lines) + "\n")
    print(f"wrote {OUT_H}")

    # preview: one row per font, the ten digits side by side, lit cells amber on a dark panel
    gap = 2
    fig, axes = plt.subplots(len(fonts), 1, figsize=(13, 2.3 * len(fonts)), facecolor="#111")
    for ax, (name, digits) in zip(axes, fonts):
        strip = np.zeros((H, len(digits) * (W + gap) - gap), bool)
        for d, bm in enumerate(digits):
            strip[:, d * (W + gap): d * (W + gap) + W] = bm
        ys, xs = np.nonzero(strip)
        ax.set_facecolor("#111")
        oy, ox = np.nonzero(~strip)
        ax.scatter(ox, oy, s=30, marker="s", color="#1c1c1c")
        ax.scatter(xs, ys, s=30, marker="s", color="#ffb000")
        ax.set_xlim(-1, strip.shape[1])
        ax.set_ylim(H, -1)
        ax.set_aspect("equal")
        ax.set_xticks([])
        ax.set_yticks([])
        for sp in ax.spines.values():
            sp.set_visible(False)
        ax.set_title(f"{name}  ({W} x {H} pixels per digit)", color="#ddd", fontsize=11, loc="left")
    fig.tight_layout()
    fig.savefig(OUT_PNG, dpi=110, facecolor=fig.get_facecolor())
    print(f"wrote {os.path.normpath(OUT_PNG)}")


if __name__ == "__main__":
    main()
