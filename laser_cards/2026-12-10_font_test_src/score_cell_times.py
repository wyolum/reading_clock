# The score test cell in Times New Roman (Justin 2026-12-11: "same size, but times new roman"): the same four
# lines, 0.60 mm cap height, in an 18.6 x 4.68 mm cell, one black stroke layer. Times is an outline font, so
# what is scored is the outline of each letter, not a single line down its middle.
import sys
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
FONT = '/System/Library/Fonts/Supplemental/Times New Roman.ttf'
CAP, M, WIDTH, PITCH = 0.60, 0.5, 18.6, 1.6      # cap height, margin, cell width in mm; line pitch in cap heights
LINES = ('The quick brown fox jumps',
         'over the lazy dog 0123456789',
         '1Il rn B8 0O S5 Z2 g9 a e c o',
         'Pico GP2 330R DIN 5V 100nF')
f = TTFont(FONT); gs = f.getGlyphSet(); cmap = f.getBestCmap(); adv = f['hmtx']
k = CAP / f['OS/2'].sCapHeight                    # mm per font unit
height = CAP + (len(LINES) - 1) * PITCH * CAP + CAP / 3 + 2 * M
paths, widest = [], 0.0
for m, s in enumerate(LINES):
    x, y = M, M + CAP + m * PITCH * CAP
    for ch in s:
        g = cmap[ord(ch)]
        pen = SVGPathPen(gs, ntos=lambda v: f'{v:.4f}'.rstrip('0').rstrip('.'))
        gs[g].draw(TransformPen(pen, (k, 0, 0, -k, x, y)))
        if pen.getCommands(): paths.append(pen.getCommands())
        x += adv[g][0] * k
    widest = max(widest, x + M)
if widest > WIDTH: raise SystemExit(f'ERROR: a line is {widest:.2f} mm with margins, wider than the {WIDTH} mm cell')
out = f'{sys.argv[1]}/2026-12-11_clock_note_score_cell_times.svg'
open(out, 'w').write('\n'.join([
    '<?xml version="1.0" encoding="UTF-8"?>',
    f'<svg xmlns="http://www.w3.org/2000/svg" width="{WIDTH}mm" height="{height:.2f}mm" viewBox="0 0 {WIDTH} {height:.2f}">',
    '<title>Clock note score test cell, Times New Roman, 0.60 mm cap</title>',
    # every letter in one path, so xTool Studio sees a single object: as one path per letter it was "a collection
    # of objects" and its grid tool takes only one (Justin 2026-12-11)
    f'<path id="SCORE_times_0p60mm" fill="none" stroke="#000000" stroke-width="0.02" d="{" ".join(paths)}"/>',
    '</svg>']))
print(f'{WIDTH} x {height:.2f} mm, widest line {widest - 2 * M:.2f} mm, {len(paths)} letters')
