# One cell of the score test, alone: four lines of 0.60 mm cap text in a single black stroke layer, no labels
# and no outline. Justin 2026-12-11: "just do one, I'll make the grid in studio" (xTool Studio would not keep
# the per-cell color layers apart, so he copies this block and sets power and speed on each copy there).
import sys, cards
from cards import Card, Tl
from geom import text_width
CAP, M = 0.60, 0.5      # cap height and margin, mm
# At 24.8 mm wide three columns did "not quite fit" on the card beside xTool's own markup, with "plenty of
# length"; Justin 2026-12-11 asked for the width cut "by 75%", read here as to 75 % of it: 18.6 mm, four lines.
LINES = ('The quick brown fox jumps',
         'over the lazy dog 0123456789',
         '1Il rn B8 0O S5 Z2 g9 a e c o',
         'Pico GP2 330R DIN 5V 100nF')
WIDTH = 18.6
assert max(text_width(s, CAP) for s in LINES) + 2 * M <= WIDTH
cards.CW = WIDTH
cards.CH = CAP + (len(LINES) - 1) * 1.6 * CAP + CAP / 3 + 2 * M   # cap, the lines after it, descenders
c = Card()
c.layer('SCORE_text_0p60mm', '#000000', 'line')
for m, s in enumerate(LINES):
    Tl(c, 'SCORE_text_0p60mm', s, M, M + CAP + m * 1.6 * CAP, CAP)
out = sys.argv[1]
c.svg(f'{out}/2026-12-11_clock_note_score_cell.svg', 'Clock note score test cell, 0.60 mm cap')
print(f'{cards.CW:.2f} x {cards.CH:.2f} mm')
