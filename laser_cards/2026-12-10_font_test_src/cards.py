import math, sys, numpy as np
from PIL import Image, ImageDraw
from geom import text_fill, text_line, text_width, render_strokes

CW, CH = 86.0, 54.0
class Card:
    def __init__(s): s.layers = {}
    def layer(s, name, color, kind): s.layers.setdefault(name, dict(color=color, kind=kind, fills=[], lines=[]))
    def fill(s, name, loops): s.layers[name]['fills'].append(loops)
    def line(s, name, pls): s.layers[name]['lines'].extend(pls)

    def svg(s, path, title):
        f = lambda v: f"{v:.4f}".rstrip('0').rstrip('.')
        out = [f'<?xml version="1.0" encoding="UTF-8"?>',
               f'<svg xmlns="http://www.w3.org/2000/svg" width="{f(CW)}mm" height="{f(CH)}mm" viewBox="0 0 {f(CW)} {f(CH)}">',
               f'<title>{title}</title>']
        for name, L in s.layers.items():
            if L['kind'] == 'fill':
                out.append(f'<g id="{name}" fill="{L["color"]}" stroke="none">')
                for loops in L['fills']:
                    d = ' '.join('M' + ' L'.join(f'{f(x)},{f(y)}' for x, y in lp) + ' Z' for lp in loops)
                    out.append(f'<path fill-rule="evenodd" d="{d}"/>')
            else:
                out.append(f'<g id="{name}" fill="none" stroke="{L["color"]}" stroke-width="0.02">')
                for pl in L['lines']:
                    out.append('<polyline points="' + ' '.join(f'{f(x)},{f(y)}' for x, y in pl) + '"/>')
            out.append('</g>')
        out.append('</svg>')
        open(path, 'w').write('\n'.join(out))

    def preview(s, path, ppm=40, bg=(28, 32, 40), zoom=None):
        x0, y0, x1, y1 = zoom or (0, 0, CW, CH)
        W, H = int((x1 - x0) * ppm), int((y1 - y0) * ppm)
        img = np.zeros((H, W, 3), np.uint8); img[:] = bg
        T = lambda p: ((p[0] - x0) * ppm, (p[1] - y0) * ppm)
        for name, L in s.layers.items():
            if name == 'GUIDE_outline_do_not_engrave': continue
            col = (235, 235, 230) if L['kind'] == 'fill' else (150, 220, 255)
            if L['kind'] == 'fill':
                for loops in L['fills']:
                    pts = [T(p) for lp in loops for p in lp]
                    bx0 = max(0, int(min(p[0] for p in pts)) - 1); by0 = max(0, int(min(p[1] for p in pts)) - 1)
                    bx1 = min(W, int(max(p[0] for p in pts)) + 2); by1 = min(H, int(max(p[1] for p in pts)) + 2)
                    if bx1 <= bx0 or by1 <= by0: continue
                    acc = np.zeros((by1 - by0, bx1 - bx0), bool)
                    for lp in loops:
                        m = Image.new('1', (bx1 - bx0, by1 - by0), 0)
                        ImageDraw.Draw(m).polygon([(T(p)[0] - bx0, T(p)[1] - by0) for p in lp], fill=1)
                        acc ^= np.array(m, bool)
                    img[by0:by1, bx0:bx1][acc] = col
            else:
                im = Image.fromarray(img); d = ImageDraw.Draw(im)
                for pl in L['lines']:
                    d.line([T(p) for p in pl], fill=col, width=max(1, int(0.08 * ppm)))
                img = np.array(im)
        im = Image.fromarray(img); d = ImageDraw.Draw(im)
        d.rectangle([T((0, 0)), (T((CW, CH))[0] - 1, T((CW, CH))[1] - 1)], outline=(90, 200, 220), width=2)
        im.save(path)

W7 = 1 / 7
def wr(cap): return max(W7, 0.05 / cap)

def T(card, layer, s, x, y, cap, anchor='l'):
    if anchor == 'c': x -= text_width(s, cap) / 2
    if anchor == 'r': x -= text_width(s, cap)
    card.fill(layer, text_fill(s, x, y, cap, wr(cap)))

def Tl(card, layer, s, x, y, cap, anchor='l'):
    if anchor == 'c': x -= text_width(s, cap) / 2
    card.line(layer, text_line(s, x, y, cap))

def guide(card):
    card.layer('GUIDE_outline_do_not_engrave', '#00B0F0', 'line')
    card.line('GUIDE_outline_do_not_engrave', [[(0, 0), (CW, 0), (CW, CH), (0, CH), (0, 0)]])
