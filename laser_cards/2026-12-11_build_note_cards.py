"""Lay the note to the future out for laser scoring on 86 x 54 mm anodized aluminum tiles.

Justin 2026-12-11: "Lets start over... I want to do 1 row of 3 pages per tile." Each tile holds three tall
pages side by side. Later the same day: "First page it the title page.... next page is the larger font index,
third page start in a small text." So page 1 is the title in big letters, page 2 the index in letters larger
than the text, and the note's text starts on page 3 in the small letters and flows on from page to page.

Settled by his tests the same day: letters 0.60 mm tall, single-line font, scored (not filled) at 30 % power
and 400 mm/s on the xTool P3.

Run:  python 2026-12-11_build_note_cards.py
Reads ../2026-12-07_note_to_the_future.md; writes one SVG and one preview PNG per tile beside this script.
"""
import math, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '2026-12-10_font_test_src'))
import cards
from cards import Card
from geom import text_line, text_width
from glyphs import G

# two characters the note uses that the font lacked
G['"'] = [[(1.3, 6), (1.3, 4.5)], [(2.7, 6), (2.7, 4.5)]]
G['_'] = [[(0, -0.8), (4, -0.8)]]

NOTE = os.path.join(HERE, '..', '2026-12-07_note_to_the_future.md')
STAMP = '2026-12-11'
CW, CH = cards.CW, cards.CH            # tile, mm
CAP = 0.60                             # letter height, mm; one character advances by CAP
PITCH = 1.6 * CAP                      # line to line, mm
# Tile edge to text, and between pages, mm. At 2.0 and 2.5 the text ran to 11 pages, 13 with the title and the
# index: a fifth tile for one page. At 1.5 and 2.0 a page holds one more character and one more line, the text
# is 10 pages, and everything is on 4 tiles.
MARGIN, GUTTER = 1.5, 2.0
PAGES_PER_TILE = 3
PAGE_W = (CW - 2 * MARGIN - (PAGES_PER_TILE - 1) * GUTTER) / PAGES_PER_TILE
COLS = int((PAGE_W / (CAP / 6) + 2) / 6)                  # characters per line
HEAD_Y = MARGIN + CAP                                     # baseline of the page's header line
BODY_Y = HEAD_Y + 2 * PITCH                               # baseline of the first body line
ROWS = int((CH - MARGIN - CAP / 3 - BODY_Y) / PITCH) + 1  # body lines per page; CAP / 3 is for descenders
assert text_width('x' * COLS, CAP) <= PAGE_W
# Tile 1 was engraved on 2026-12-11 with 51 lines on page 3 and an index made by a pagination that let one long
# paragraph run off the bottom of page 5. With that fixed, 51 lines a page needs a 13th page and moves two index
# entries. 52 lines on the pages of tiles 2 to 4, at a line pitch 2 % tighter so the last line sits where it
# did, gives 12 pages and exactly the index that is already engraved.
ROWS_REST = ROWS + 1
PITCH_REST = PITCH * (ROWS - 1) / (ROWS_REST - 1)


def rows_on(body_page):
    """Body lines on body page body_page (0-based; body page 0 is page 3, on tile 1)."""
    return ROWS if body_page == 0 else ROWS_REST


def clean(s):
    """Markdown marks out: bold, italics, code ticks."""
    s = s.replace('**', '').replace('`', '')
    return re.sub(r'\*([^*]+)\*', r'\1', s).strip()


def wrap(text, width, first='', rest=''):
    """Word wrap to width characters; first and rest are the prefixes of the first and the following lines.
    A word longer than a line (a file path) is broken after a / or _ where it can be, else anywhere."""
    lines, cur, prefix = [], '', first
    for word in text.split():
        while True:
            room = width - len(prefix) - len(cur) - (1 if cur else 0)
            if len(word) <= room:
                cur += (' ' if cur else '') + word
                break
            if len(word) > width - len(rest) and room >= 8:      # a long word: put what fits here
                cut = max(word.rfind('/', 0, room), word.rfind('_', 0, room)) + 1 or room
                cur += (' ' if cur else '') + word[:cut]
                word = word[cut:]
            lines.append(prefix + cur)
            cur, prefix = '', rest
    if cur:
        lines.append(prefix + cur)
    return lines


def blocks(md):
    """The note as a list of (kind, lines): 'head' for a section heading, 'text' for everything else."""
    out, rows, header = [], md.split('\n'), None
    title = None
    i = 0
    while i < len(rows):
        r = rows[i].rstrip()
        i += 1
        if not r:
            header = None
            continue
        if r.startswith('# '):
            title = clean(r[2:])
        elif r.startswith('## '):
            out.append(('head', wrap(clean(r[3:]).upper(), COLS)))
        elif r.startswith('|'):
            cells = [clean(c) for c in r.strip('|').split('|')]
            if header is None:
                header = cells
                i += 1                                   # the |---| row
            else:                                        # a table row reads "column: cell. column: cell."
                parts = [f'{h}: {c}' if h else c for h, c in zip(header, cells) if c]
                out.append(('text', wrap('. '.join(p.rstrip('.') for p in parts) + '.', COLS, '- ', '  ')))
        elif r.startswith('- '):
            out.append(('text', wrap(clean(r[2:]), COLS, '- ', '  ')))
        elif re.match(r'\d+\. ', r):
            n, rest = r.split('. ', 1)
            out.append(('text', wrap(clean(rest), COLS, n + '. ', ' ' * (len(n) + 2))))
        else:
            out.append(('text', wrap(clean(r), COLS)))
    if title is None:
        raise SystemExit('ERROR: the note has no "# " title line')
    return title, out


def paginate(bl):
    """Blocks into pages of at most ROWS lines, a blank line between blocks. A heading is kept with at least
    3 lines of what follows it. Returns the pages and, for each heading, the page it starts on (0-based)."""
    pages, cur, where = [], [], []
    for k, (kind, lines) in enumerate(bl):
        need = len(lines) + (1 if cur else 0)
        if kind == 'head':
            need += 1 + min(3, len(bl[k + 1][1])) if k + 1 < len(bl) else 0
        if cur and len(cur) + need > rows_on(len(pages)) and (kind == 'head' or len(lines) <= 3):
            pages.append(cur)
            cur = []
        if len(cur) >= rows_on(len(pages)):              # full page: break here, no blank line carried over
            pages.append(cur)
            cur = []
        if cur:
            cur.append('')
        if kind == 'head':
            where.append((lines, len(pages)))
        for ln in lines:                                 # a long paragraph runs on over the page break
            if len(cur) >= rows_on(len(pages)):
                pages.append(cur)
                cur = []
            cur.append(ln)
    if cur:
        pages.append(cur)
    over = [k for k, pg in enumerate(pages) if len(pg) > rows_on(k)]
    if over:
        raise SystemExit(f'ERROR: body pages {over} have too many lines')
    return pages, where


FRONT = 2                              # pages before the text: the title page and the index
TITLE_CAP, SUB_CAP, INDEX_CAP = 2.0, 1.0, 1.0    # letter heights on those two pages, mm


def centered(lines, x, y, cap, pitch=1.6):
    """Strokes for lines centered on the page whose left edge is x, first baseline y; and the next free baseline."""
    out = []
    for ln in lines:
        if text_width(ln, cap) > PAGE_W:
            raise SystemExit(f'ERROR: "{ln}" at {cap} mm is wider than the page')
        out += text_line(ln, x + (PAGE_W - text_width(ln, cap)) / 2, y, cap)
        y += pitch * cap
    return out, y


def title_page(title, x, n_pages):
    """Page 1: the note's title in big letters, then what this is and how to read it."""
    n_tiles = math.ceil(n_pages / PAGES_PER_TILE)
    cols = lambda cap: int((PAGE_W / (cap / 6) + 2) / 6)
    out, y = centered(wrap(title.upper(), cols(TITLE_CAP)), x, MARGIN + 6 + TITLE_CAP, TITLE_CAP)
    for para in ('The reading clock', 'Built December 2026',
                 f'{n_pages} pages on {n_tiles} tiles, three to a tile, read left to right',
                 f'The small letters are {CAP:.1f} mm tall: use a magnifier',
                 f'Engraved {STAMP}'):
        more, y = centered(wrap(para, cols(SUB_CAP)), x, y + 1.6 * SUB_CAP, SUB_CAP)
        out += more
    if y > CH - MARGIN:
        raise SystemExit('ERROR: the title page runs off the tile')
    return out


def index_page(where, x):
    """Page 2: the sections and their pages, in INDEX_CAP letters. A heading on body page k is on page k + 1 + FRONT."""
    cols = int((PAGE_W / (INDEX_CAP / 6) + 2) / 6)
    L = ['INDEX', '']
    for lines, p in where:
        head = re.sub(r'^(\d+\. .)(.*)$', lambda m: m.group(1) + m.group(2).lower(), ' '.join(lines))
        num = str(p + 1 + FRONT)
        n = head.split('. ')[0]
        w = wrap(head, cols - len(num) - 2, '', ' ' * (len(n) + 2))
        w[-1] = w[-1] + ' ' + '.' * (cols - len(w[-1]) - len(num) - 2) + ' ' + num
        L += w
    out, pitch = [], 1.6 * INDEX_CAP
    y = BODY_Y + INDEX_CAP - CAP
    if y + (len(L) - 1) * pitch > CH - MARGIN - INDEX_CAP / 3:
        raise SystemExit(f'ERROR: the index is {len(L)} lines at {INDEX_CAP} mm, more than the page holds')
    for r, ln in enumerate(L):
        out += text_line(ln, x, y + r * pitch, INDEX_CAP)
    return out


def write_svg(path, title, strokes):
    """One black path holding every stroke: a single object in xTool Studio. No outline of the tile (Justin
    2026-12-11: "no border.."), so what Studio imports is the text alone, MARGIN in from each edge of the tile."""
    f = lambda v: f'{v:.3f}'.rstrip('0').rstrip('.')
    d = ' '.join('M' + ' L'.join(f'{f(x)},{f(y)}' for x, y in pl) for pl in strokes)
    open(path, 'w').write('\n'.join([
        '<?xml version="1.0" encoding="UTF-8"?>',
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{f(CW)}mm" height="{f(CH)}mm" viewBox="0 0 {f(CW)} {f(CH)}">',
        f'<title>{title}</title>',
        f'<path id="SCORE_30pct_400mms" fill="none" stroke="#000000" stroke-width="0.02" d="{d}"/>',
        '</svg>']))


# The first tile "came out good, but tilted... I need a jig to hold it" (Justin 2026-12-11). The jig is a pocket
# the laser cuts for itself: a tile-sized hole in a scrap sheet fixed to the bed, so its edges are square to the
# machine. The hole and the text are in one file, so the text lands square and in place on a tile dropped in
# the hole. A half-round notch on the lower edge is for a fingertip to lift the tile out.
# A hole cut right through would let the tile fall through as well, so it is a pocket instead, engraved about
# 0.5 mm deep at high power and low speed (Justin 2026-12-11: "how about we engrave with high power slow
# speed.. we can get 0.5mm that way"): a filled shape, JIG_CLEAR larger than the tile all round.
JIG_PAD, NOTCH_R, JIG_CLEAR = 5.0, 6.0, 0.15     # sheet shown around the pocket, notch radius, clearance, mm


def write_jig_svg(path, title, strokes):
    """The tile's text (black line, score) inside the jig's pocket (blue fill, engraved once in the scrap sheet)."""
    f = lambda v: f'{v:.3f}'.rstrip('0').rstrip('.')
    o = JIG_PAD
    d = ' '.join('M' + ' L'.join(f'{f(x + o)},{f(y + o)}' for x, y in pl) for pl in strokes)
    w, h = CW + 2 * o, CH + 2 * o + NOTCH_R
    e = JIG_CLEAR
    hole = (f'M{f(o - e)},{f(o - e)} H{f(o + CW + e)} V{f(o + CH + e)} H{f(o + CW / 2 + NOTCH_R)} '
            f'A{f(NOTCH_R)},{f(NOTCH_R)} 0 0 1 {f(o + CW / 2 - NOTCH_R)},{f(o + CH + e)} H{f(o - e)} Z')
    open(path, 'w').write('\n'.join([
        '<?xml version="1.0" encoding="UTF-8"?>',
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{f(w)}mm" height="{f(h)}mm" viewBox="0 0 {f(w)} {f(h)}">',
        f'<title>{title}</title>',
        f'<path id="JIG_pocket_engrave_once_in_scrap" fill="#0000FF" stroke="none" d="{hole}"/>',
        f'<path id="SCORE_30pct_400mms" fill="none" stroke="#000000" stroke-width="0.02" d="{d}"/>',
        '</svg>']))


def write_pocket_svg(path):
    """The jig's pocket alone (Justin 2026-12-11: "remove the text."): the filled shape, its top left corner at 0, 0."""
    f = lambda v: f'{v:.3f}'.rstrip('0').rstrip('.')
    w, h = CW + 2 * JIG_CLEAR, CH + 2 * JIG_CLEAR
    hole = (f'M0,0 H{f(w)} V{f(h)} H{f(w / 2 + NOTCH_R)} A{f(NOTCH_R)},{f(NOTCH_R)} 0 0 1 {f(w / 2 - NOTCH_R)},{f(h)} H0 Z')
    open(path, 'w').write('\n'.join([
        '<?xml version="1.0" encoding="UTF-8"?>',
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{f(w)}mm" height="{f(h + NOTCH_R)}mm" viewBox="0 0 {f(w)} {f(h + NOTCH_R)}">',
        '<title>Reading clock note, jig pocket for one tile</title>',
        f'<path id="JIG_pocket_engrave_once_in_scrap" fill="#0000FF" stroke="none" d="{hole}"/>',
        '</svg>']))


write_pocket_svg(os.path.join(HERE, f'{STAMP}_clock_note_jig_pocket.svg'))
md = re.sub(r'(?m)^\s*!\[.*\n', '', open(NOTE).read())     # pictures have their own tile (2026-12-24_build_qr_card.py)
missing = sorted({ch for ch in clean(re.sub(r'[#|\n]', ' ', md)) if ch not in G})
if missing:
    raise SystemExit(f'ERROR: the font has no shape for {missing}')
title, bl = blocks(md)
body, where = paginate(bl)
pages = [None] * FRONT + body                      # the title page and the index are drawn by themselves
n_tiles = math.ceil(len(pages) / PAGES_PER_TILE)
for t in range(n_tiles):
    c = Card()
    c.layer('SCORE_30pct_400mms', '#000000', 'line')
    for k in range(PAGES_PER_TILE):
        p = t * PAGES_PER_TILE + k
        if p >= len(pages):
            break
        x = MARGIN + k * (PAGE_W + GUTTER)
        if p == 0:
            c.line('SCORE_30pct_400mms', title_page(title, x, len(pages)))
            continue
        right = f'page {p + 1} of {len(pages)}'
        c.line('SCORE_30pct_400mms', text_line('Reading clock note', x, HEAD_Y, CAP))
        c.line('SCORE_30pct_400mms', text_line(right, x + PAGE_W - text_width(right, CAP), HEAD_Y, CAP))
        c.line('SCORE_30pct_400mms', [[(x, HEAD_Y + 0.5 * PITCH), (x + PAGE_W, HEAD_Y + 0.5 * PITCH)]])
        if p == 1:
            c.line('SCORE_30pct_400mms', index_page(where, x))
            continue
        pitch = PITCH if p == FRONT else PITCH_REST
        for r, ln in enumerate(pages[p]):
            c.line('SCORE_30pct_400mms', text_line(ln, x, BODY_Y + r * pitch, CAP))
    name = f'{STAMP}_clock_note_tile_{t + 1}_of_{n_tiles}'
    write_svg(os.path.join(HERE, name + '.svg'), f'Reading clock note, tile {t + 1} of {n_tiles}', c.layers['SCORE_30pct_400mms']['lines'])
    write_jig_svg(os.path.join(HERE, name + '_in_jig.svg'), f'Reading clock note, tile {t + 1} of {n_tiles}, in its jig pocket', c.layers['SCORE_30pct_400mms']['lines'])
    c.preview(os.path.join(HERE, name + '_preview.png'), ppm=40)
    if t == 0:
        c.preview(os.path.join(HERE, f'{STAMP}_clock_note_pages_1_2_preview.png'), ppm=60, zoom=(0, 0, MARGIN + 2 * PAGE_W + 1.5 * GUTTER, CH))
print(f'{COLS} characters by {ROWS} lines (page 3) or {ROWS_REST} lines (later pages), page {PAGE_W:.2f} mm wide; {len(pages)} pages on {n_tiles} tiles; '
      f'last page {len(pages[-1] or [])} lines')
for lines, p in where:
    print(f'  page {p + 1 + FRONT}: {" ".join(lines)}')
