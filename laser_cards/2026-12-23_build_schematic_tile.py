"""Schematic of the reading clock as a line drawing for laser scoring on one 86 x 54 mm anodized aluminium tile.

Justin 2026-12-23: "we need a schematic (the line drawing should work well on the laser)". Every mark is a single
line, the letters are the single-stroke font of the note tiles, and the whole drawing is one path, so it scores
with the settings found on 2026-12-11: 30 % power, 400 mm/s on the xTool P3.

What it shows, as built in December 2026 (sources: LightBoxUltim8x8/pcb/2026-11-21_build_carrier.py for the
carrier board, 2026-12-07_note_to_the_future.md section 5, and Justin's decisions of 2026-12-05):
  one 5 V supply feeds the screw terminal J2 on both carrier boards; on each board F1 (3 A blade fuse), then the
  +5V rail with D4 (reverse-polarity crowbar) and C1 (bulk capacitor) across it; on board 1 only, D1 from +5V to
  the Pico 2 W's VSYS, GP26 the APA102 clock and GP27 the data into tile T0; nine tiles in a chain on each board;
  board 2's first tile takes clock and data from board 1's last tile; +5V and GND joined between the boards.
The barrel jack is inner +5.1 V, outer ground (Justin 2026-12-23). The supply's voltage under load is not known here.

Run:  python 2026-12-23_build_schematic_tile.py
Writes 2026-12-23_clock_schematic_tile.svg and 2026-12-23_clock_schematic_tile_preview.png beside this script.
"""
import math, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '2026-12-10_font_test_src'))
from geom import text_line, text_width

CW, CH = 86.0, 54.0                    # tile, mm (measured 2026-12-11)
MARGIN = 1.5
CAP = 0.70                             # labels
CAP_NOTE = 0.62                        # the four lines of notes; the note tiles' text is 0.60
STAMP = '2026-12-23'
S = []                                 # polylines, mm, y down


def line(*pts): S.append(list(pts))


def text(s, x, y, cap=CAP, anchor='l'):
    """Text with its baseline at y; anchor l, c or r puts x at the left, center or right."""
    w = text_width(s, cap)
    x0 = x - (0 if anchor == 'l' else w / 2 if anchor == 'c' else w)
    if x0 < MARGIN - 1e-6 or x0 + w > CW - MARGIN + 1e-6:
        raise SystemExit(f'ERROR: "{s}" runs off the tile: {x0:.2f} to {x0 + w:.2f} mm')
    S.extend(text_line(s, x0, y, cap))


def text_up(s, x, y, cap=CAP):
    """Text turned a quarter turn, reading upward, centered on y, with its baseline on the vertical line at x."""
    w = text_width(s, cap)
    S.extend([[(x + py, y + w / 2 - px) for px, py in pl] for pl in text_line(s, 0, 0, cap)])   # letters lie left of x


def circle(x, y, r, n=16): line(*[(x + r * math.cos(2 * math.pi * k / n), y + r * math.sin(2 * math.pi * k / n)) for k in range(n + 1)])


def box(x0, y0, x1, y1): line((x0, y0), (x1, y0), (x1, y1), (x0, y1), (x0, y0))


def dashed(x0, y0, x1, y1, on=1.2, off=0.8):
    """Dashed rectangle: a board outline."""
    for (ax, ay), (bx, by) in [((x0, y0), (x1, y0)), ((x1, y0), (x1, y1)), ((x1, y1), (x0, y1)), ((x0, y1), (x0, y0))]:
        L = math.hypot(bx - ax, by - ay)
        n = max(1, round((L + off) / (on + off)))
        step = (L + off) / n
        for k in range(n):
            a, b = k * step / L, min(1.0, (k * step + step - off) / L)
            line((ax + (bx - ax) * a, ay + (by - ay) * a), (ax + (bx - ax) * b, ay + (by - ay) * b))


def dot(x, y): circle(x, y, 0.3, 10)   # a joint between wires


def diode(x, y, up, label):
    """Diode on a vertical wire at x, centered on y. up: the cathode (bar) is toward the top. Label on the left."""
    h, w = 0.8, 0.8
    s = -1 if up else 1                # direction of current flow along y
    line((x - w, y - s * h), (x + w, y - s * h), (x, y + s * h), (x - w, y - s * h))
    line((x - w, y + s * h), (x + w, y + s * h))
    text(label, x - w - 0.5, y + CAP / 2, anchor='r')


def cap_sym(x, y, label):
    """Polarized capacitor on a vertical wire at x, plates at y -+ 0.4, + plate on top. Returns the two wire ends."""
    w = 1.1
    line((x - w, y - 0.4), (x + w, y - 0.4))
    line((x - w, y + 0.4), (x + w, y + 0.4))
    line((x + 0.6, y - 1.5), (x + 1.2, y - 1.5)); line((x + 0.9, y - 1.8), (x + 0.9, y - 1.2))     # the + mark
    text(label, x - w - 0.5, y + CAP / 2, anchor='r')
    return y - 0.4, y + 0.4


Y5, YG = 14.0, 43.0                    # the +5V and GND rails
Y_FEED5, Y_FEEDG = 7.0, 47.0           # supply wires to board 2, above and below the boards

# ---- title
text('READING CLOCK: SCHEMATIC', MARGIN, 4.6, 1.4)
text('AS BUILT, DECEMBER 2026', CW - MARGIN, 4.6, CAP, 'r')

# ---- supply
SX = 6.0
box(1.5, 20, 10.5, 32)
for k, s in enumerate(['SUPPLY', '5.1 V DC', '10 A']):
    text(s, SX, 23.2 + 2.6 * k, CAP, 'c')
text('+', SX + 0.8, 19.3, 1.0); text('-', SX + 0.8, 34.0, 1.0)
line((SX, 20), (SX, Y_FEED5), (82.5, Y_FEED5), (82.5, Y5 - 0.6))          # + to board 2's J2
line((SX, Y5), (13.5 - 0.6, Y5)); dot(SX, Y5)                             # + to board 1's J2
line((SX, 32), (SX, Y_FEEDG), (82.5, Y_FEEDG), (82.5, YG + 0.6))          # - to board 2's J2
line((SX, YG), (13.5 - 0.6, YG)); dot(SX, YG)                             # - to board 1's J2


def supply_parts(xj, xf0, xf1, xd4, xc1, rail_to):
    """J2 terminals at xj, fuse from xf0 to xf1 (either order), D4 and C1 across the rails; rails run on to rail_to."""
    circle(xj, Y5, 0.6); circle(xj, YG, 0.6)
    d = 1 if xf0 > xj else -1
    if d > 0: text('J2', xj, Y5 - 1.3, CAP, 'c')
    else: text('J2', xj - 0.9, Y5 - 1.3, CAP, 'r')     # beside the supply wire that comes down onto this terminal
    line((xj + d * 0.6, Y5), (xf0, Y5))
    box(min(xf0, xf1), Y5 - 0.8, max(xf0, xf1), Y5 + 0.8); line((xf0, Y5), (xf1, Y5))
    text('F1', (xf0 + xf1) / 2, Y5 - 1.3, CAP, 'c')
    line((xf1, Y5), (rail_to, Y5))
    line((xj + d * 0.6, YG), (rail_to, YG))
    line((xd4, Y5), (xd4, 23.2)); diode(xd4, 24.0, True, 'D4'); line((xd4, 24.8), (xd4, YG)); dot(xd4, Y5); dot(xd4, YG)
    top, bot = cap_sym(xc1, 30.0, 'C1')
    line((xc1, Y5), (xc1, top)); line((xc1, bot), (xc1, YG)); dot(xc1, Y5); dot(xc1, YG)


TW, TH, TGX, TGY = 2.4, 4.0, 0.9, 4.0  # one tile's box, and the gaps between boxes
YROW = [35.0, 27.0, 19.0]              # top of the boxes in the bottom, middle and top rows
PIN = [1.3, 2.7]                       # clock and data on a box's side, below its top
YC, YD = YROW[0] + PIN[0], YROW[0] + PIN[1]   # the wires into T0


def tiles(x0):
    """Nine tiles as a 3 x 3 grid with its left edge at x0, laid out as seen from the front (Justin 2026-12-23:
    "Label the tiles T0 ... T8"): T0 to T2 along the bottom left to right, T3 to T5 in the middle right to left,
    T6 to T8 along the top left to right, joined in that order by the clock and data wires. A dashed frame
    stands for the +5V and GND that every tile takes. Returns the x of the grid's right edge."""
    col = lambda k: x0 + k * (TW + TGX)
    for t in range(9):
        r = t // 3
        c = t % 3 if r != 1 else 2 - t % 3
        box(col(c), YROW[r], col(c) + TW, YROW[r] + TH)
        text(f'T{t}', col(c) + TW / 2, YROW[r] + TH / 2 + CAP / 2, CAP, 'c')
        if t % 3 < 2:                              # on to the next tile in the row
            xa = col(min(c, c + (1 if r != 1 else -1))) + TW
            for dy in PIN: line((xa, YROW[r] + dy), (xa + TGX, YROW[r] + dy))
        elif r < 2:                                # up to the row above, in the same column
            for dx in (0.8, 1.6): line((col(c) + dx, YROW[r]), (col(c) + dx, YROW[r + 1] + TH))
    x1 = col(2) + TW
    dashed(x0 - 0.5, YROW[2] - 1.0, x1 + 0.5, YROW[0] + TH + 1.0, on=0.6, off=0.4)
    xm = (x0 + x1) / 2
    line((xm, Y5), (xm, YROW[2] - 1.0)); dot(xm, Y5)
    line((xm, YROW[0] + TH + 1.0), (xm, YG)); dot(xm, YG)
    return x1


# ---- board 1: supply parts, the Pico, nine tiles
B1X1, B2X0 = 52.0, 55.0                # board 1's right edge and board 2's left edge
dashed(12.0, 9.5, B1X1, 45.8)
supply_parts(13.5, 15.0, 19.5, 21.5, 25.5, B1X1)
PX0, PX1, PY0, PY1 = 28.0, 38.0, 22.0, 40.0
box(PX0, PY0, PX1, PY1)
text('PICO 2 W', (PX0 + PX1) / 2, 29.0, CAP, 'c')
line((31, Y5), (31, 17.2)); diode(31, 18.0, False, 'D1'); line((31, 18.8), (31, PY0)); dot(31, Y5)
text('VSYS', 29.0, PY0 + 1.5)
line((30, PY1), (30, YG)); dot(30, YG); text('GND', 30.5, PY1 - 0.8, CAP, 'c')
T1X0 = 41.5
for y, pin in [(YC, 'GP26'), (YD, 'GP27')]:
    text(pin, PX1 - 0.5, y + CAP / 2, CAP, 'r')
    line((PX1, y), (T1X0, y))
text('CLK', 39.5, YC - 0.5, CAP, 'c'); text('DAT', 39.5, YD + 0.5 + CAP, CAP, 'c')
t1x1 = tiles(T1X0)
text('+5V', 34.0, Y5 - 0.7); text('GND', 34.0, YG - 0.7)
text('BOARD 1: LEFT PANEL SEEN FROM THE FRONT', 13.0, 45.2)

# ---- between the boards: clock and data from board 1's T8 (top right) to board 2's T0 (bottom left), rails joined
T2X0 = 57.0
y8 = YROW[2]
line((t1x1, y8 + PIN[0]), (53.9, y8 + PIN[0]), (53.9, YC), (T2X0, YC))
line((t1x1, y8 + PIN[1]), (53.0, y8 + PIN[1]), (53.0, YD), (T2X0, YD))
text_up('DAT', 53.0 - 0.2, 29.0); text_up('CLK', 53.9 + 0.2 + CAP, 29.0)     # beside their long upright runs
line((B1X1, Y5), (B2X0, Y5)); line((B1X1, YG), (B2X0, YG))

# ---- board 2: nine tiles, supply parts (no Pico)
dashed(B2X0, 9.5, 84.5, 45.8)
tiles(T2X0)
supply_parts(82.5, 80.5, 77.0, 74.5, 71.0, B2X0)
text('BOARD 2: RIGHT PANEL', 68.5, 45.2)

# ---- notes
# Jack polarity from Justin, 2026-12-23: "inner +5.1v, outer ground".
NOTES = [
    'POWER: 5.1 V DC, 10 A SUPPLY. BARREL JACK: INNER +5.1 V, OUTER GROUND. WIRED TO J2 ON BOTH BOARDS.',
    'F1: 3 A BLADE FUSE. D4: SS54, BLOWS F1 IF THE SUPPLY IS REVERSED. C1: 1000 uF (470 uF ON BOARD 2). D1: 1N5819, FEEDS THE PICO.',
    'PICO 2 W: GP26 (PIN 31) CLOCK, GP27 (PIN 32) DATA, VSYS (PIN 39). 3.3 V SIGNALS, NO LEVEL SHIFTER. USB FOR THE PROGRAM.',
    'TILE: WYOLUM ULTIM8X8, 8 X 8 APA102 LEDS, 1152 IN ALL. TILES ARE DRAWN WHERE THEY SIT, SEEN FROM THE FRONT.',
    '+5V AND GND GO TO EVERY TILE, AND ARE JOINED BETWEEN THE BOARDS AT EACH TILE ROW.',
]
for k, s in enumerate(NOTES):
    text(s, MARGIN, 48.7 + k * 1.05, CAP_NOTE)

xs = [x for pl in S for x, _ in pl]; ys = [y for pl in S for _, y in pl]
if min(xs) < MARGIN - 0.01 or max(xs) > CW - MARGIN + 0.01 or min(ys) < MARGIN - 0.01 or max(ys) > CH - 0.8:
    raise SystemExit(f'ERROR: drawing leaves the tile: x {min(xs):.2f} to {max(xs):.2f}, y {min(ys):.2f} to {max(ys):.2f}')

f = lambda v: f'{v:.3f}'.rstrip('0').rstrip('.')
d = ' '.join('M' + ' L'.join(f'{f(x)},{f(y)}' for x, y in pl) for pl in S)


def svg(stroke_w, bg):
    return '\n'.join([
        '<?xml version="1.0" encoding="UTF-8"?>',
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{f(CW)}mm" height="{f(CH)}mm" viewBox="0 0 {f(CW)} {f(CH)}">',
        '<title>Reading clock schematic, one tile</title>', bg,
        f'<path id="SCORE_30pct_400mms" fill="none" stroke="#000000" stroke-width="{stroke_w}" d="{d}"/>',
        '</svg>'])


out = os.path.join(HERE, f'{STAMP}_clock_schematic_tile.svg')
open(out, 'w').write(svg(0.02, ''))
# preview: the same lines at about the scored width, with the tile's edge drawn
tmp = out[:-4] + '_preview.svg'
open(tmp, 'w').write(svg(0.08, f'<rect width="{f(CW)}" height="{f(CH)}" fill="#ffffff" stroke="#999999" stroke-width="0.1"/>'))
subprocess.run(['rsvg-convert', '-z', '7', '-o', out[:-4] + '_preview.png', tmp], check=True)
os.remove(tmp)
print(f'{len(S)} strokes; x {min(xs):.2f} to {max(xs):.2f}, y {min(ys):.2f} to {max(ys):.2f} mm; wrote {os.path.basename(out)}')
