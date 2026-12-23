# Score test card for the clock's note to the future: 0.60 mm cap text, power by speed, one layer per cell.
# Justin 2026-12-11: 0.6 mm is readable and "score is cleaner than etch"; this finds the clearest power and speed.
# Rows are power, columns are speed, around 20 % at 200 mm/s, the setting that was readable (Justin 2026-12-11).
import sys, colorsys, cards
from cards import Card, guide, Tl
CAP = 0.60
POWERS = (10, 20, 30)              # percent; 3 by 3 because each layer is entered by hand (Justin 2026-12-11)
SPEEDS = (100, 200, 400)           # mm/s
LINES = ('The quick brown fox jumps over the lazy',
         '0123456789 1Il rn B8 0O S5 Z2 g9 a e c o',
         'Pico GP2 330R DIN 5V 100nF GND 64-bit')
# One stroke color per cell, so each is its own layer. 15 evenly spaced hues were "too close together for XTool
# Studio to differentiate" (Justin 2026-12-11), so these are far apart: every channel is 00, 80 or FF, and any
# two differ by at least half the range in some channel. Not black (labels) and not near the guide's blue.
COLORS = ('#FF0000', '#00FF00', '#0000FF',
          '#FFFF00', '#FF00FF', '#FF8000',
          '#808080', '#800000', '#008000')
assert len(set(COLORS)) == len(POWERS) * len(SPEEDS)
X0, Y0, DX, DY = 9.0, 11.0, 25.5, 13.0

c = Card(); guide(c)
c.layer('LABELS_score_20pct_200mms', '#000000', 'line')
Tl(c, 'LABELS_score_20pct_200mms', 'Score test  0.60 mm cap  power by speed  P3 CO2  2026-12-11', 2, 3.2, 1.1)
for j, v in enumerate(SPEEDS):
    Tl(c, 'LABELS_score_20pct_200mms', f'{v} mm/s', X0 + j * DX, 7.4, 1.0)
n = len(POWERS) * len(SPEEDS)
for i, p in enumerate(POWERS):
    y = Y0 + i * DY
    Tl(c, 'LABELS_score_20pct_200mms', f'{p}%', 2, y + 2.6, 1.0)
    for j, v in enumerate(SPEEDS):
        k = i * len(SPEEDS) + j
        name = f'SCORE_{p:02d}pct_{v}mms'
        c.layer(name, COLORS[k], 'line')
        for m, s in enumerate(LINES):
            Tl(c, name, s, X0 + j * DX, y + 1.2 + m * 1.6 * CAP, CAP)
out = sys.argv[1]
c.svg(f'{out}/2026-12-11_clock_note_score_power_speed_test.svg', 'Clock note score test, 0.60 mm cap, power by speed')
c.preview(f'{out}/2026-12-11_clock_note_score_power_speed_test_preview.png', ppm=20)
print('bottom', Y0 + (len(POWERS) - 1) * DY + 1.2 + 2 * 1.6 * CAP, 'right', X0 + 2 * DX + (len(LINES[1]) - 1/3) * CAP)
