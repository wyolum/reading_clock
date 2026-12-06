"""2026-12-04 Build the laser file for the reading clock face: one sheet of 6 mm
clear acrylic across both carrier boards, with the colon engraved on the seam.

Two 208 mm carriers edge to edge give a 416 x 208 face. Each carrier has eight
perimeter holes: corners (+/-98, +/-98) and mid-sides (+/-98, 0), (0, +/-98)
from its center. The face uses all of them except the two mid-side holes next
to the seam, which sit under the colon. No standoffs go in those two holes.

The colon is two squares, two LED pixels on a side, level with the middle of
the time digits (rows 0 to 17 of 24) and three rows either side of it.

The colon squares have rounded corners, in the proportion of a printed baffle
cell (6.8 mm opening, about 0.5 mm of extruder rounding in each corner).

Both pixel areas are frosted (engraved all over) so the face diffuses the LEDs,
out to the outside of the baffle walls, 183.2 mm square on each board. They are
blue in the file, the other engraving is black, so the laser software can give
the big areas their own settings.

"Now Reading:" is left CLEAR inside the left frosted area, beside the reader
digits (LED rows 19 to 23), ending half a pixel inside the area's right edge so
the last letter keeps a frosted rim. Those rows of the left panel are never
lit by the firmware.

The book of the reading is engraved in the top margin, split around the two
screws at the seam: the title (italic) ends just left of them, the author
starts just right of them. "Division Street: America" by Studs Terkel, 1967.
The bottom margin has the place and date the same way: "Chicago" | "Jan 1, 2027".

The engraving goes on the BACK of the sheet, so the file is drawn as the laser
sees it: back side up, mirrored left to right. The preview shows the front.

Colors as in the light box pane files: red hairline = cut, black fill = engrave.
The xTool P3 work area is 915 x 458, so the sheet fits in one piece.

Usage: python3 2026-12-04_build_face.py OUT_SVG OUT_PREVIEW_PNG
"""
import subprocess
import sys

from matplotlib.font_manager import FontProperties
from matplotlib.path import Path
from matplotlib.textpath import TextPath

BOARD = 208.0               # carrier outside
CORNER_R = 4.0
ROD_C = 98.0                # perimeter holes, from the carrier center
HOLE_D = 3.5                # M3 loose: two boards have to line up behind one sheet
PITCH = 7.62
N_LED = 24
TIME_ROWS = 17              # rows of the time digits, from the top of the lit field
COLON_ROWS = 3              # colon squares sit this many rows above and below the digits' middle
COLON_SIDE = 2 * PITCH      # 15.24
COLON_R = COLON_SIDE * 0.5 / 6.8   # 1.12: corner radius, scaled from a baffle cell
LABEL = "Now Reading:"
LABEL_CAP = 13.0            # height of the capital letters, mm
LABEL_ROWS = (19, 24)       # LED rows of the reader digits (READER_Y = 19, 5 rows), half-open
LABEL_INSET = PITCH / 2     # label ends this far left of the left field's right edge
FROST = 2 * 91.6            # frosted square per board: the outside of the baffle perimeter wall (EDGE = 91.6)
TITLE, AUTHOR = "Division Street: America", "by Studs Terkel"
PLACE, DATE = "Chicago", "Jan 1, 2027"
TOP_CAP = 4.5               # capitals of the top line, mm; the title is then 84 mm of the 88 mm between screws
HEAD_KEEP = 5.0             # text stays this far from a screw hole center (pan head d 5.6, plus 2.2)
W, H = 2 * BOARD, BOARD


def fail(msg):
    print(f"ERROR: {msg}", file=sys.stderr)
    sys.exit(1)


def holes():
    """Hole centers, origin at the top left of the face, y down."""
    pts = []
    for b in range(2):
        cx = BOARD / 2 + b * BOARD
        seam_side = 1 if b == 0 else -1
        for dx in (-ROD_C, 0, ROD_C):
            for dy in (-ROD_C, 0, ROD_C):
                if dx == 0 and dy == 0:
                    continue
                if dy == 0 and dx == seam_side * ROD_C:
                    continue            # mid-side hole next to the seam: under the colon
                pts.append((cx + dx, BOARD / 2 + dy))
    return pts


def colon():
    """Top left corners of the two colon squares."""
    field_top = (BOARD - N_LED * PITCH) / 2
    mid = field_top + TIME_ROWS / 2 * PITCH
    return [(W / 2 - COLON_SIDE / 2, mid + s * COLON_ROWS * PITCH - COLON_SIDE / 2) for s in (-1, 1)]


def label_path(mirror):
    """SVG path data for the label (x mirrored about the sheet if mirror), plus its front-view
    bounding box (x0, y0, x1, y1)."""
    font = FontProperties(family="DejaVu Sans", weight="bold")
    cap = TextPath((0, 0), "H", size=100, prop=font).get_extents().height
    tp = TextPath((0, 0), LABEL, size=100 * LABEL_CAP / cap, prop=font)
    box = tp.get_extents()
    field_top = (BOARD - N_LED * PITCH) / 2
    field_right = BOARD - field_top                      # right edge of the left LED field
    y_mid = field_top + sum(LABEL_ROWS) / 2 * PITCH
    dx = field_right - LABEL_INSET - box.x1
    base = y_mid + LABEL_CAP / 2                         # baseline: capitals centered on the digit rows
    n_per = {Path.MOVETO: 1, Path.LINETO: 1, Path.CURVE3: 2, Path.CURVE4: 3, Path.CLOSEPOLY: 1}
    cmd = {Path.MOVETO: "M", Path.LINETO: "L", Path.CURVE3: "Q", Path.CURVE4: "C"}
    out, i, v, c = [], 0, tp.vertices, tp.codes
    while i < len(c):
        k = c[i]
        if k not in n_per:
            fail(f"unexpected path code {k} in the label outline")
        if k == Path.CLOSEPOLY:
            out.append("Z")
        else:
            out.append(cmd[k] + " " + " ".join(f"{(W - x - dx) if mirror else (x + dx):.3f},{base - y:.3f}"
                                           for x, y in v[i:i + n_per[k]]))
        i += n_per[k]
    x0, x1 = box.x0 + dx, box.x1 + dx
    y0, y1 = base - box.y1, base - box.y0
    if x0 < field_top or y1 > BOARD - field_top:
        fail(f"label runs outside the left LED field: x0 = {x0:.1f}, y1 = {y1:.1f}")
    return " ".join(out), (x0, y0, x1, y1)


def top_text(text, style, mirror, x_left=None, x_right=None, bottom=False):
    """SVG path data for one piece of the top (or bottom) line, vertically centered on that screw row,
    with its front-view x range. Give x_left or x_right."""
    font = FontProperties(family="DejaVu Sans", weight="bold", style=style)
    cap = TextPath((0, 0), "H", size=100, prop=font).get_extents().height
    tp = TextPath((0, 0), text, size=100 * TOP_CAP / cap, prop=font)
    box = tp.get_extents()
    dx = x_left - box.x0 if x_left is not None else x_right - box.x1
    base = BOARD / 2 + (ROD_C if bottom else -ROD_C) + TOP_CAP / 2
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
            out.append(cmd[k] + " " + " ".join(f"{(W - x - dx) if mirror else (x + dx):.3f},{base - y:.3f}"
                                               for x, y in tp.vertices[i:i + n_per[k]]))
        i += n_per[k]
    x0, x1 = box.x0 + dx, box.x1 + dx
    margin = (BOARD - N_LED * PITCH) / 2
    lo, hi = (BOARD - margin, BOARD - 0.5) if bottom else (0.5, margin)
    if base - box.y1 < lo or base - box.y0 > hi:
        fail(f"'{text}' does not fit the {'bottom' if bottom else 'top'} margin")
    for hx in (BOARD / 2 + b * BOARD + d for b in range(2) for d in (-ROD_C, 0, ROD_C)):
        if x0 - HEAD_KEEP < hx < x1 + HEAD_KEEP:
            fail(f"'{text}' (x {x0:.1f} to {x1:.1f}) runs into the top screw at x = {hx:.1f}")
    return " ".join(out), (x0, x1)


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    out_svg, out_png = sys.argv[1:]
    pts = holes()
    if len(pts) != 14:
        fail(f"expected 14 holes, got {len(pts)}")
    squares = colon()
    for x, y in squares:
        for hx, hy in pts:
            # nearest point of the square to the hole center
            nx, ny = min(max(hx, x), x + COLON_SIDE), min(max(hy, y), y + COLON_SIDE)
            gap = ((hx - nx) ** 2 + (hy - ny) ** 2) ** 0.5 - HOLE_D / 2
            if gap < 3:
                fail(f"colon square at ({x:.1f}, {y:.1f}) is {gap:.1f} mm from the hole at ({hx:.1f}, {hy:.1f})")
    r = CORNER_R
    outline = (f"M {r},0 H {W - r} A {r},{r} 0 0 1 {W},{r} V {H - r} A {r},{r} 0 0 1 {W - r},{H} "
               f"H {r} A {r},{r} 0 0 1 0,{H - r} V {r} A {r},{r} 0 0 1 {r},0 Z")

    def drawing(mirror):
        """The SVG lines; mirror = True gives the sheet as the laser sees it, back side up."""
        side = "BACK SIDE UP (mirrored)" if mirror else "front view"
        svg = [f'<?xml version="1.0" encoding="UTF-8" standalone="no"?>',
               f'<svg xmlns="http://www.w3.org/2000/svg" width="{W:g}mm" height="{H:g}mm" viewBox="0 0 {W:g} {H:g}" version="1.1">',
               f'  <title>Reading clock face, 6 mm clear, {side}: red = cut, black = engrave, blue = frost</title>',
               '  <g id="engrave">']
        for x, y in squares:
            xs = W - x - COLON_SIDE if mirror else x
            svg.append(f'    <rect x="{xs:.3f}" y="{y:.3f}" width="{COLON_SIDE:.3f}" height="{COLON_SIDE:.3f}" '
                       f'rx="{COLON_R:.3f}" ry="{COLON_R:.3f}" fill="#000000" stroke="none" />')
        d, box = label_path(mirror)
        for bi in range(2):                              # frosted pixel areas; the label is a clear hole in the left one
            x = bi * BOARD + (BOARD - FROST) / 2
            x = W - x - FROST if mirror else x
            y = (BOARD - FROST) / 2
            area = f"M {x:.3f},{y:.3f} h {FROST:.3f} v {FROST:.3f} h {-FROST:.3f} Z"
            svg.append(f'    <path id="frost_{"left" if bi == 0 else "right"}" d="{area}{" " + d if bi == 0 else ""}" '
                       f'fill="#0000ff" fill-rule="evenodd" stroke="none" />')
        seam_l, seam_r = BOARD - (BOARD / 2 - ROD_C), BOARD + (BOARD / 2 - ROD_C)     # the two seam screws
        for text, style, kw in ((TITLE, "italic", {"x_right": seam_l - HEAD_KEEP}),
                                (AUTHOR, "normal", {"x_left": seam_r + HEAD_KEEP}),
                                (PLACE, "normal", {"x_right": seam_l - HEAD_KEEP, "bottom": True}),
                                (DATE, "normal", {"x_left": seam_r + HEAD_KEEP, "bottom": True})):
            d, span = top_text(text, style, mirror, **kw)
            svg.append(f'    <path d="{d}" fill="#000000" stroke="none" />')
            if not mirror:
                print(f"margin text '{text}': x {span[0]:.1f} to {span[1]:.1f}, capitals {TOP_CAP} mm")
        svg.append('  </g>')
        svg.append('  <g id="cut" fill="none" stroke="#ff0000" stroke-width="0.1">')
        for x, y in pts:
            svg.append(f'    <circle cx="{W - x if mirror else x:.3f}" cy="{y:.3f}" r="{HOLE_D / 2:.3f}" />')
        svg.append(f'    <path d="{outline}" />')
        svg.append('  </g>')
        svg.append('</svg>')
        return svg, box

    svg, box = drawing(True)
    with open(out_svg, "w") as f:
        f.write("\n".join(svg) + "\n")
    svg, box = drawing(False)                            # the preview is the front view
    # preview: thicker lines on white, lit fields sketched in grey, so it reads on screen
    field = N_LED * PITCH
    m = (BOARD - field) / 2
    prev = "\n".join(svg).replace('stroke-width="0.1"', 'stroke-width="0.6"').replace(
        '<g id="engrave">',
        f'<rect width="{W:g}" height="{H:g}" fill="#ffffff" />'
        + "".join(f'<rect x="{m + b * BOARD:.2f}" y="{m:.2f}" width="{field:.2f}" height="{field:.2f}" fill="#e6e6e6" />'
                  for b in range(2))
        + f'<line x1="{W / 2:g}" y1="0" x2="{W / 2:g}" y2="{H:g}" stroke="#999" stroke-width="0.3" stroke-dasharray="3 3" />'
        + '<g id="engrave">')
    done = subprocess.run(["rsvg-convert", "-w", "1400", "-o", out_png], input=prev.encode(), capture_output=True)
    if done.returncode != 0:
        fail(f"rsvg-convert failed: {done.stderr.decode(errors='replace')}")
    print(f"saved {out_svg} ({W:g} x {H:g} mm, {len(pts)} holes d {HOLE_D}, colon squares {COLON_SIDE:.2f} at y = "
          + ", ".join(f"{y + COLON_SIDE / 2:.1f}" for _, y in squares) + f", corner r {COLON_R:.2f}; label "
          + f"x {box[0]:.1f} to {box[2]:.1f}, y {box[1]:.1f} to {box[3]:.1f}, front view; file is mirrored) and {out_png}")


if __name__ == "__main__":
    main()
