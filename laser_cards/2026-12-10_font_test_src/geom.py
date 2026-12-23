import math, numpy as np
from PIL import Image, ImageDraw
from glyphs import G

def render_strokes(polylines, hw, ppu, extra=()):
    pts = [p for pl in polylines for p in pl] + [p for pg in extra for p in pg]
    xmin = min(p[0] for p in pts) - hw - 0.1; ymin = min(p[1] for p in pts) - hw - 0.1
    xmax = max(p[0] for p in pts) + hw + 0.1; ymax = max(p[1] for p in pts) + hw + 0.1
    W = int(math.ceil((xmax - xmin) * ppu)) + 2; H = int(math.ceil((ymax - ymin) * ppu)) + 2
    im = Image.new('1', (W, H), 0); d = ImageDraw.Draw(im)
    T = lambda p: ((p[0] - xmin) * ppu, (p[1] - ymin) * ppu)
    r = hw * ppu
    for pl in polylines:
        for i in range(len(pl) - 1):
            (x0, y0), (x1, y1) = T(pl[i]), T(pl[i + 1])
            L = math.hypot(x1 - x0, y1 - y0)
            if L > 1e-9:
                nx, ny = -(y1 - y0) / L * r, (x1 - x0) / L * r
                d.polygon([(x0 + nx, y0 + ny), (x1 + nx, y1 + ny), (x1 - nx, y1 - ny), (x0 - nx, y0 - ny)], fill=1)
        for p in pl:
            x, y = T(p); d.ellipse([x - r, y - r, x + r, y + r], fill=1)
    for pg in extra:
        d.polygon([T(p) for p in pg], fill=1)
    a = np.array(im, dtype=bool)
    loops = trace(a)
    return [[(x / ppu + xmin, y / ppu + ymin) for x, y in lp] for lp in loops]

def trace(a):
    a = np.pad(a, 1)
    nxt = {}
    def add(s, e): nxt.setdefault(s, []).append(e)
    up = a[1:-1, 1:-1] & ~a[:-2, 1:-1]; dn = a[1:-1, 1:-1] & ~a[2:, 1:-1]
    lf = a[1:-1, 1:-1] & ~a[1:-1, :-2]; rt = a[1:-1, 1:-1] & ~a[1:-1, 2:]
    for y, x in zip(*np.nonzero(up)): add((x, y), (x + 1, y))
    for y, x in zip(*np.nonzero(rt)): add((x + 1, y), (x + 1, y + 1))
    for y, x in zip(*np.nonzero(dn)): add((x + 1, y + 1), (x, y + 1))
    for y, x in zip(*np.nonzero(lf)): add((x, y + 1), (x, y))
    loops = []
    while nxt:
        s = next(iter(nxt)); lp = [s]; c = s
        while True:
            lst = nxt[c]; e = lst.pop()
            if not lst: del nxt[c]
            if e == s: break
            lp.append(e); c = e
        loops.append(simplify(lp, 0.9))
    return [l for l in loops if len(l) >= 3]

def rdp(pts, eps):
    if len(pts) < 3: return pts
    (x0, y0), (x1, y1) = pts[0], pts[-1]
    dx, dy = x1 - x0, y1 - y0; L = math.hypot(dx, dy) or 1e-12
    dmax, idx = 0, 0
    for i in range(1, len(pts) - 1):
        dd = abs(dy * (pts[i][0] - x0) - dx * (pts[i][1] - y0)) / L
        if dd > dmax: dmax, idx = dd, i
    if dmax > eps:
        return rdp(pts[:idx + 1], eps)[:-1] + rdp(pts[idx:], eps)
    return [pts[0], pts[-1]]

def simplify(lp, eps):
    n = len(lp); keep = []
    for i in range(n):
        a, b, c = lp[i - 1], lp[i], lp[(i + 1) % n]
        if (b[0] - a[0]) * (c[1] - b[1]) != (b[1] - a[1]) * (c[0] - b[0]): keep.append(b)
    if len(keep) < 4: return keep
    j = max(range(len(keep)), key=lambda i: (keep[i][0] - keep[0][0]) ** 2 + (keep[i][1] - keep[0][1]) ** 2)
    p1 = rdp(keep[:j + 1], eps); p2 = rdp(keep[j:] + [keep[0]], eps)
    return p1[:-1] + p2[:-1]

_cache = {}
def glyph_outline(ch, wratio):
    key = (ch, round(wratio, 4))
    if key not in _cache:
        pls = [[(x, -y) for x, y in pl] for pl in G[ch]]
        _cache[key] = render_strokes(pls, wratio * 6 / 2, 36) if pls else []
    return _cache[key]

ADV = 6.0
def text_width(s, cap): return (len(s) * ADV - 2) * cap / 6

def text_fill(s, x, y, cap, wratio):
    sc = cap / 6; loops = []
    for i, ch in enumerate(s):
        for lp in glyph_outline(ch, wratio):
            loops.append([(x + (i * ADV + u) * sc, y + v * sc) for u, v in lp])
    return loops

def text_line(s, x, y, cap):
    sc = cap / 6; out = []
    for i, ch in enumerate(s):
        for pl in G[ch]:
            q = [(x + (i * ADV + u) * sc, y - v * sc) for u, v in pl]
            if len(q) == 2 and q[0] == q[1]:
                e = 0.15 * sc; q = [(q[0][0] - e, q[0][1]), (q[0][0] + e, q[0][1])]
            out.append(q)
    return out
