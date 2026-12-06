"""2026-12-05 Mockup of the reading clock face, front view: lit digits as the
firmware draws them (2026-12-04_reading_clock.ino), behind the engraved face
(2026-12-04_build_face.py): frosted colon and "Now Reading:" label.

Usage: python3 2026-12-05_face_mockup.py HH MM READER OUT_PNG
"""
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.font_manager import FontProperties
from matplotlib.patches import Circle, FancyBboxPatch, PathPatch
from matplotlib.textpath import TextPath
from matplotlib.transforms import Affine2D

BOARD, PITCH, PW, DH = 208.0, 7.62, 24, 24
DW = 2 * PW
TIME_W, TIME_H, TIME_T, READER_Y = 11, 17, 3, 19          # as in the firmware
ROD_C, HOLE_D, CORNER_R = 98.0, 3.5, 4.0
COLON_SIDE, COLON_ROWS = 2 * PITCH, 3
COLON_R = COLON_SIDE * 0.5 / 6.8
LABEL, LABEL_CAP, LABEL_ROWS, LABEL_INSET = "Now Reading:", 13.0, (19, 24), PITCH / 2
CELL = PITCH - 0.82                                        # baffle opening
FIELD_TOP = (BOARD - PW * PITCH) / 2
W, H = 2 * BOARD, BOARD
DIGITS = [0b111101101101111, 0b010110010010111, 0b111001111100111, 0b111001111001111, 0b101101111001001,
          0b111100111001111, 0b111100111101111, 0b111001001001001, 0b111101111101111, 0b111101111001111]
SEG = [0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F]


def big_digit(fb, d, x0, y0, w, h, t):
    mid, s = (h - t) // 2, SEG[d]
    for y in range(h):
        for x in range(w):
            on = ((s & 1 and y < t) or (s & 8 and y >= h - t) or (s & 64 and mid <= y < mid + t)
                  or (s & 32 and x < t and y < mid + t) or (s & 2 and x >= w - t and y < mid + t)
                  or (s & 16 and x < t and y >= mid) or (s & 4 and x >= w - t and y >= mid))
            if on:
                fb[y0 + y, x0 + x] = True


def small_text(fb, text, x0, y0):
    for ch in text:
        bits = DIGITS[int(ch)]
        for r in range(5):
            for c in range(3):
                if bits & (1 << (14 - 3 * r - c)):
                    fb[y0 + r, x0 + c] = True
        x0 += 4


def main():
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    hh, mm, reader, out = int(sys.argv[1]), int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
    fb = np.zeros((DH, DW), dtype=bool)
    for k, d in enumerate([hh // 10, hh % 10, mm // 10, mm % 10]):
        big_digit(fb, d, (k // 2) * PW + (k % 2) * (TIME_W + 2), 0, TIME_W, TIME_H, TIME_T)
    r = str(reader)
    small_text(fb, r, PW, READER_Y)                        # flush left on the right panel

    fig = plt.figure(figsize=(14, 7), facecolor="#101214")
    ax = fig.add_axes([0, 0, 1, 1])                      # the picture is exactly the faceplate, 2:1
    ax.set_facecolor("#101214")
    ax.add_patch(FancyBboxPatch((0, 0), W, H, boxstyle=f"round,pad=0,rounding_size={CORNER_R}",
                                fc="#1b1e22", ec="#59636e", lw=1.2))
    FROST = 2 * 91.6
    for b in range(2):                                     # frosted pixel areas
        ax.add_patch(plt.Rectangle((b * BOARD + (BOARD - FROST) / 2, (BOARD - FROST) / 2), FROST, FROST,
                                   fc="#9aa3ab", ec="none"))
    for y in range(DH):
        for x in range(DW):
            cx = (x // PW) * BOARD + FIELD_TOP + (x % PW + 0.5) * PITCH
            cy = FIELD_TOP + (y + 0.5) * PITCH
            ax.add_patch(FancyBboxPatch((cx - CELL / 2, cy - CELL / 2), CELL, CELL,
                                        boxstyle="round,pad=0,rounding_size=0.5",
                                        fc="#ffb000" if fb[y, x] else "#8f98a0", ec="none"))
    frost = "#dfe6ea"
    mid = FIELD_TOP + TIME_H / 2 * PITCH
    for s in (-1, 1):
        ax.add_patch(FancyBboxPatch((W / 2 - COLON_SIDE / 2, mid + s * COLON_ROWS * PITCH - COLON_SIDE / 2),
                                    COLON_SIDE, COLON_SIDE, boxstyle=f"round,pad=0,rounding_size={COLON_R}",
                                    fc=frost, ec="none", alpha=0.85))
    font = FontProperties(family="DejaVu Sans", weight="bold")
    cap = TextPath((0, 0), "H", size=100, prop=font).get_extents().height
    tp = TextPath((0, 0), LABEL, size=100 * LABEL_CAP / cap, prop=font)
    box = tp.get_extents()
    base = FIELD_TOP + sum(LABEL_ROWS) / 2 * PITCH + LABEL_CAP / 2
    dx = BOARD - FIELD_TOP - LABEL_INSET - box.x1
    ax.add_patch(plt.Rectangle((box.x0 + dx - 2, base - box.y1 - 2), box.width + 4, box.height + 4,
                               fc="#9aa3ab", ec="none"))  # plain frost under the label, no cell pattern
    ax.add_patch(PathPatch(tp, fc="#23272c", ec="none",    # clear letters: the dark inside shows through
                           transform=Affine2D().scale(1, -1).translate(dx, base) + ax.transData))
    for text, style, right, x, yc in (("Division Street: America", "italic", True, BOARD - 6 - 5.0, 6),
                                      ("by Studs Terkel", "normal", False, BOARD + 6 + 5.0, 6),
                                      ("Chicago", "normal", True, BOARD - 6 - 5.0, BOARD - 6),
                                      ("Jan 1, 2027", "normal", False, BOARD + 6 + 5.0, BOARD - 6)):
        f2 = FontProperties(family="DejaVu Sans", weight="bold", style=style)
        c2 = TextPath((0, 0), "H", size=100, prop=f2).get_extents().height
        t2 = TextPath((0, 0), text, size=100 * 4.5 / c2, prop=f2)
        b2 = t2.get_extents()
        ax.add_patch(PathPatch(t2, fc=frost, ec="none", alpha=0.85,
                               transform=Affine2D().scale(1, -1).translate(x - (b2.x1 if right else b2.x0), yc + 2.25)
                               + ax.transData))
    for b in range(2):
        seam = 1 if b == 0 else -1
        for hx in (-ROD_C, 0, ROD_C):
            for hy in (-ROD_C, 0, ROD_C):
                if (hx == 0 and hy == 0) or (hy == 0 and hx == seam * ROD_C):
                    continue
                ax.add_patch(Circle((BOARD / 2 + b * BOARD + hx, BOARD / 2 + hy), 2.8, fc="#8f979f", ec="none"))
    ax.set_xlim(0, W)
    ax.set_ylim(H, 0)
    ax.set_aspect("equal")
    ax.axis("off")
    fig.savefig(out, dpi=130, facecolor=fig.get_facecolor())
    print(f"saved {out}")


if __name__ == "__main__":
    main()
