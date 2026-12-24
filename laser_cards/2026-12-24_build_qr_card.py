"""One card with two QR codes for the note to the future (Justin 2026-12-24: "one card w/ both qr codes etched light on
dark background. text titles for "Setup URL" and "App URL"").

  Setup URL  http://192.168.42.1         the setup page. Only on the clock's own network, RdgClock, which it starts when it
                                         has no WiFi to join
  App URL    http://readingclock.local   the clock's own page, on whatever WiFi the clock has joined. By name, because its
                                         number on the network can change

Writes, beside this script, 2026-12-24_clock_qr_card.svg: one 86 x 54 mm tile holding two objects (Justin 2026-12-24: "QR
code must be etched, not scored. text is scored"):
  ETCH_qr_codes   blue filled shape: the LIGHT squares and the light border of both codes. The dark squares are holes in it
                  and stay bare metal
  SCORE_text      black lines: the titles and the lines under the codes
Also a preview PNG, and ../images/2026-12-24_clock_qr_codes.png, dark on white, for the note itself.

Run:  python 2026-12-24_build_qr_card.py
"""
import importlib.util, os, subprocess, sys

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '2026-12-10_font_test_src'))
from geom import text_line, text_width

STAMP = '2026-12-24'
CW, CH, MARGIN = 86.0, 54.0, 1.5       # tile and margin, mm
QUIET = 4                              # light border around a code, in squares: what the QR standard asks for
MOD = 1.35                             # one square, mm
TITLE_CAP, CAP = 2.2, 0.9              # letter heights, mm
CODES = [('Setup URL', 'HTTP://192.168.42.1', ['http://192.168.42.1', 'First join WiFi RdgClock, no password']),
         ('App URL', 'HTTP://READINGCLOCK.LOCAL', ['http://readingclock.local', 'On the same WiFi as the clock'])]

spec = importlib.util.spec_from_file_location('qr', os.path.join(HERE, '..', 'firmware', '2026-12-05_build_setup_qr.py'))
qr = importlib.util.module_from_spec(spec)
spec.loader.exec_module(qr)


def matrix(text):
    """The code as a bool array, True = dark, with the light border around it."""
    m = np.array(qr.build(text)[0]).astype(bool)
    if m.shape != (21, 21):
        raise SystemExit(f'ERROR: the code for {text} is {m.shape}, not 21 x 21')
    return np.pad(m, QUIET)


def outline(cells, x0, y0):
    """Closed loops around the True cells, straight runs merged. Filled even-odd they give back the cells, and
    neighbours leave no seam between them."""
    n, m = cells.shape
    on = lambda r, c: 0 <= r < n and 0 <= c < m and cells[r, c]
    nxt = {}
    for r in range(n):
        for c in range(m):
            if not cells[r, c]:
                continue
            for a, b, out in (((c, r), (c + 1, r), not on(r - 1, c)), ((c + 1, r), (c + 1, r + 1), not on(r, c + 1)),
                              ((c + 1, r + 1), (c, r + 1), not on(r + 1, c)), ((c, r + 1), (c, r), not on(r, c - 1))):
                if out:
                    nxt.setdefault(a, []).append(b)
    loops = []
    while nxt:
        start = cur = next(iter(nxt))
        pts = [start]
        while True:
            to = nxt[cur].pop()
            if not nxt[cur]:
                del nxt[cur]
            if to == start:
                break
            pts.append(to)
            cur = to
        k = len(pts)
        keep = [p for i, p in enumerate(pts) if (p[0] - pts[i - 1][0]) * (pts[(i + 1) % k][1] - p[1])
                != (p[1] - pts[i - 1][1]) * (pts[(i + 1) % k][0] - p[0])]
        loops.append([(x0 + x * MOD, y0 + y * MOD) for x, y in keep])
    return loops


def build():
    side = (21 + 2 * QUIET) * MOD
    gap = CW - 2 * MARGIN - 2 * side
    if gap < 1:
        raise SystemExit('ERROR: the two codes do not fit side by side')
    S, Q = [], []                          # text strokes, outlines of the etched area
    y0 = MARGIN + TITLE_CAP + 1.8
    for k, (title, url, cap) in enumerate(CODES):
        x0 = MARGIN + k * (side + gap)
        S += text_line(title, x0 + (side - text_width(title, TITLE_CAP)) / 2, MARGIN + TITLE_CAP, TITLE_CAP)
        Q += outline(~matrix(url), x0, y0)
        for j, s in enumerate(cap):
            if text_width(s, CAP) > side:
                raise SystemExit(f'ERROR: "{s}" is wider than the code')
            S += text_line(s, x0 + (side - text_width(s, CAP)) / 2, y0 + side + 2.4 + j * 1.8, CAP)
    ys = [y for pl in S + Q for _, y in pl]; xs = [x for pl in S + Q for x, _ in pl]
    if min(xs) < MARGIN - .01 or max(xs) > CW - MARGIN + .01 or min(ys) < MARGIN - .01 or max(ys) > CH - MARGIN + .01:
        raise SystemExit(f'ERROR: off the tile: x {min(xs):.2f} to {max(xs):.2f}, y {min(ys):.2f} to {max(ys):.2f}')
    f = lambda v: f'{v:.3f}'.rstrip('0').rstrip('.')
    path = lambda pls, end='': ' '.join('M' + ' L'.join(f'{f(x)},{f(y)}' for x, y in pl) + end for pl in pls)

    def svg(etch, score, width, back=''):
        return '\n'.join([
            '<?xml version="1.0" encoding="UTF-8"?>',
            f'<svg xmlns="http://www.w3.org/2000/svg" width="{f(CW)}mm" height="{f(CH)}mm" viewBox="0 0 {f(CW)} {f(CH)}">',
            '<title>Reading clock QR codes: Setup URL and App URL</title>' + back,
            f'<path id="ETCH_qr_codes" fill="{etch}" fill-rule="evenodd" stroke="none" d="{path(Q, " Z")}"/>',
            f'<path id="SCORE_text" fill="none" stroke="{score}" stroke-width="{width}" d="{path(S)}"/>', '</svg>'])

    out = os.path.join(HERE, f'{STAMP}_clock_qr_card')
    open(out + '.svg', 'w').write(svg('#0000FF', '#000000', 0.02))
    light = '#e1e1dc'                      # preview: the laser's mark on the dark metal
    subprocess.run(['rsvg-convert', '-w', '1720', '-o', out + '_preview.png'], check=True,
                   input=svg(light, light, 0.09, f'<rect width="{f(CW)}" height="{f(CH)}" fill="#1c2028"/>').encode())
    qx = [x for pl in Q for x, _ in pl]; qy = [y for pl in Q for _, y in pl]; tx = [x for pl in S for x, _ in pl]; ty = [y for pl in S for _, y in pl]
    for name, a, b in (('etched codes', qx, qy), ('scored text', tx, ty)):
        print(f'{name}: x {min(a):.2f} to {max(a):.2f}, y {min(b):.2f} to {max(b):.2f} mm')


build()
px = 10
two = np.concatenate([matrix(CODES[0][1]), np.zeros((29, 3), bool), matrix(CODES[1][1])], axis=1)
Image.fromarray(np.where(np.kron(two, np.ones((px, px), bool)), 0, 255).astype(np.uint8)).save(
    os.path.join(HERE, '..', 'images', f'{STAMP}_clock_qr_codes.png'))
