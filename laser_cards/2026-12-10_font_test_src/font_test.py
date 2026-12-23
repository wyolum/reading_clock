# Font test card: mixed-case text at 0.60 ... 0.30 mm cap height. Top half fill, bottom half score.
import sys, cards
from cards import Card, guide, T, Tl
from geom import text_width
SIZES = (0.60, 0.55, 0.50, 0.45, 0.40, 0.35, 0.30)
X0, X1 = 9.0, 84.0
LINES = ('The quick brown fox jumps over the lazy dog. Clock note to the future, page 2-03. ',
         '0123456789 1Il rn m w vv B8 0O S5 Z2 g9 q9 a e c o e. Pico GP2 330R DIN 5V 100nF GND ',
         'abcdefghijklmnopqrstuvwxyz ABCDEFGHIJKLMNOPQRSTUVWXYZ (a+b)/2 = 3.14; 64-bit time. ')
def fit(s, cap):
    n = int((X1 - X0 + cap / 3) / cap)
    return (s * 4)[:n].rstrip()

def ladder(c, layer, y, kind, title):
    T(c, 'LABELS', title, 2, y, 0.9)
    for cap in SIZES:
        y += 1.6 * cap + 0.55
        T(c, 'LABELS', f'{cap:.2f}', 2, y + 1.6 * cap, 0.8)
        for k, s in enumerate(LINES):
            yy = y + k * 1.6 * cap
            (T if kind == 'f' else Tl)(c, layer, fit(s, cap), X0, yy, cap)
        y += 2 * 1.6 * cap
    return y

c = Card(); guide(c)
c.layer('LABELS', '#000000', 'fill')
c.layer('FILL_15pct_800mms_200lcm', '#000000', 'fill')
c.layer('SCORE_20pct_300mms', '#E0007A', 'line')
T(c, 'LABELS', 'Font test  0.60 to 0.30 mm cap  P3 CO2  2026-12-10', 2, 3.2, 1.2)
y = ladder(c, 'FILL_15pct_800mms_200lcm', 5.6, 'f', 'Fill text, cap mm')
y = ladder(c, 'SCORE_20pct_300mms', y + 2.4, 's', 'Score text, cap mm')
print('bottom', round(y, 2), 'of', cards.CH)
out = sys.argv[1]
c.svg(f'{out}/2026-12-10_clock_note_font_test.svg', 'Clock note font test, 0.60 to 0.30 mm cap, mixed case')
c.preview(f'{out}/2026-12-10_clock_note_font_test_preview.png', ppm=20)
