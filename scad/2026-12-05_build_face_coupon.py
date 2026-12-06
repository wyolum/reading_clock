"""2026-12-05 Test coupon for the reading clock face: does an engraved (frosted)
pixel area diffuse the LEDs, and how do the marks read?

Front view, left to right:
  A, B   two small frosted patches, 4 x 4 pixels each (30.48 mm), with "No"
         left clear inside at the face's letter size. A is black, B is blue, so the laser
         software can give them different settings.
  colon  one rounded colon square.
  mark   "Terkel 2027" in 4.5 mm capitals, the size of the margin text.

A red cut outline frees the coupon from a big sheet (asked for 2026-12-05; coupons on
scrap normally have none). The engraving goes on the BACK of the sheet, so
the file is mirrored left to right (back side up). The preview is the front.

Usage: python3 2026-12-05_build_face_coupon.py OUT_SVG OUT_PREVIEW_PNG
"""
import subprocess
import sys

from matplotlib.font_manager import FontProperties
from matplotlib.path import Path
from matplotlib.textpath import TextPath

PITCH = 7.62
TILE = 4 * PITCH            # 30.48: patch side
COLON_SIDE = 2 * PITCH
COLON_R = COLON_SIDE * 0.5 / 6.8
LABEL_CAP = 13.0            # as on the face
MARK, MARK_CAP = "Terkel 2027", 4.5
W, H = 120.0, 43.0
FONT = FontProperties(family="DejaVu Sans", weight="bold")


def fail(msg):
    print(f"ERROR: {msg}", file=sys.stderr)
    sys.exit(1)


def text_d(text, cap, x_left, baseline, mirror, x_center=None):
    """SVG path data for text with capitals cap mm tall; x_center overrides x_left."""
    unit = TextPath((0, 0), "H", size=100, prop=FONT).get_extents().height
    tp = TextPath((0, 0), text, size=100 * cap / unit, prop=FONT)
    box = tp.get_extents()
    dx = x_center - (box.x0 + box.x1) / 2 if x_center is not None else x_left - box.x0
    n_per = {Path.MOVETO: 1, Path.LINETO: 1, Path.CURVE3: 2, Path.CURVE4: 3, Path.CLOSEPOLY: 1}
    cmd = {Path.MOVETO: "M", Path.LINETO: "L", Path.CURVE3: "Q", Path.CURVE4: "C"}
    out, i = [], 0
    while i < len(tp.codes):
        k = tp.codes[i]
        if k not in n_per:
            fail(f"unexpected path code {k} in '{text}'")
        if k == Path.CLOSEPOLY:
            out.append("Z")
        else:
            out.append(cmd[k] + " " + " ".join(f"{(W - x - dx) if mirror else (x + dx):.3f},{baseline - y:.3f}"
                                               for x, y in tp.vertices[i:i + n_per[k]]))
        i += n_per[k]
    return " ".join(out)


def drawing(mirror):
    def mx(x, w=0.0):
        return W - x - w if mirror else x
    side = "BACK SIDE UP (mirrored)" if mirror else "front view"
    svg = ['<?xml version="1.0" encoding="UTF-8" standalone="no"?>',
           f'<svg xmlns="http://www.w3.org/2000/svg" width="{W:g}mm" height="{H:g}mm" viewBox="0 0 {W:g} {H:g}" version="1.1">',
           f'  <title>Reading clock face frost coupon, {side}: black and blue = engrave, red = cut</title>']
    for name, x0, color in (("A", 4.0, "#000000"), ("B", 38.5, "#0000ff")):
        x = mx(x0, TILE)
        patch = f"M {x:.3f},4 h {TILE:.3f} v {TILE:.3f} h {-TILE:.3f} Z"
        word = text_d("No", LABEL_CAP, 0, 4 + TILE / 2 + LABEL_CAP / 2, mirror, x_center=x0 + TILE / 2)
        svg.append(f'  <path id="frost_{name}" d="{patch} {word}" fill="{color}" fill-rule="evenodd" stroke="none" />')
        svg.append(f'  <path d="{text_d(name, 3.0, x0, 40.0, mirror)}" fill="{color}" stroke="none" />')
    svg.append(f'  <rect x="{mx(73.0, COLON_SIDE):.3f}" y="4" width="{COLON_SIDE:.3f}" height="{COLON_SIDE:.3f}" '
               f'rx="{COLON_R:.3f}" ry="{COLON_R:.3f}" fill="#000000" stroke="none" />')
    svg.append(f'  <path d="{text_d(MARK, MARK_CAP, 73.0, 32.0, mirror)}" fill="#000000" stroke="none" />')
    svg.append(f'  <rect id="cut" x="0.5" y="0.5" width="{W - 1:g}" height="{H - 1:g}" rx="2" ry="2" '
               f'fill="none" stroke="#ff0000" stroke-width="0.1" />')
    svg.append('</svg>')
    return svg


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    out_svg, out_png = sys.argv[1:]
    with open(out_svg, "w") as f:
        f.write("\n".join(drawing(True)) + "\n")
    done = subprocess.run(["rsvg-convert", "-w", "1200", "-b", "white", "-o", out_png],
                          input="\n".join(drawing(False)).replace('stroke-width="0.1"', 'stroke-width="0.4"').encode(), capture_output=True)
    if done.returncode != 0:
        fail(f"rsvg-convert failed: {done.stderr.decode(errors='replace')}")
    print(f"saved {out_svg} ({W:g} x {H:g} mm, mirrored) and {out_png} (front view)")


if __name__ == "__main__":
    main()
