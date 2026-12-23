"""Shrink the paper copy the way the Compact OED was: several pages per sheet.

Reads  2026-12-07_reading_clock_printout.pdf (run 2026-12-07_build_printout.py first).
Writes 2026-12-07_reading_clock_printout_4up.pdf (2 x 2 pages per letter sheet)
       2026-12-07_reading_clock_printout_9up.pdf (3 x 3 pages per letter sheet)

Pages read left to right, then top to bottom. The blank page margins are cropped,
so the type is a little larger than a plain 1/2 or 1/3 reduction.

Run:
    DYLD_FALLBACK_LIBRARY_PATH=/opt/homebrew/lib \\
        /opt/homebrew/Caskroom/miniforge/base/bin/python 2026-12-07_build_printout_nup.py
"""
import re
import subprocess
import tempfile
from pathlib import Path

from weasyprint import HTML

ROOT = Path(__file__).resolve().parent
SRC = ROOT / "2026-12-07_reading_clock_printout.pdf"

PAGE_W, PAGE_H = 8.5, 11.0                    # inches, source page and sheet
CROP_X, CROP_Y, CROP_W, CROP_H = 0.4, 0.2, 7.7, 10.3   # the part of a page that has ink
M_SIDE, M_TOP, M_BOTTOM = 0.4, 0.4, 0.55      # sheet margins the inkjet can keep


def page_count():
    out = subprocess.run(["pdfinfo", str(SRC)], check=True, capture_output=True, text=True).stdout
    return int(re.search(r"^Pages:\s+(\d+)", out, re.M).group(1))


def build(n, svgs):
    """n x n pages per sheet."""
    s = min((PAGE_W - 2 * M_SIDE) / (n * CROP_W), (PAGE_H - M_TOP - M_BOTTOM) / (n * CROP_H))
    cw, ch = CROP_W * s, CROP_H * s
    left0 = (PAGE_W - n * cw) / 2
    per = n * n
    sheets = [svgs[k:k + per] for k in range(0, len(svgs), per)]
    html = [f"""<style>
@page {{ size: letter; margin: 0; }}
body {{ margin: 0; }}
.sheet {{ position: relative; width: {PAGE_W}in; height: {PAGE_H}in; break-after: page; overflow: hidden; }}
.cell {{ position: absolute; width: {cw:.4f}in; height: {ch:.4f}in; overflow: hidden; }}
.cell img {{ position: absolute; left: {-CROP_X * s:.4f}in; top: {-CROP_Y * s:.4f}in;
            width: {PAGE_W * s:.4f}in; height: {PAGE_H * s:.4f}in; }}
.foot {{ position: absolute; left: 0; width: {PAGE_W}in; top: {M_TOP + n * ch + 0.05:.4f}in;
         text-align: center; font: 6pt Georgia; }}
</style>"""]
    for k, sheet in enumerate(sheets):
        html.append('<div class="sheet">')
        for j, svg in enumerate(sheet):
            x = left0 + (j % n) * cw
            y = M_TOP + (j // n) * ch
            html.append(f'<div class="cell" style="left:{x:.4f}in;top:{y:.4f}in"><img src="{svg.as_uri()}"></div>')
        first = k * per + 1
        html.append(f'<div class="foot">Reading clock paper copy, sheet {k + 1} of {len(sheets)}: '
                    f'pages {first} to {first + len(sheet) - 1}, {n * n} per sheet</div></div>')
    out = ROOT / f"2026-12-07_reading_clock_printout_{per}up.pdf"
    doc = HTML(string="\n".join(html)).render()
    if len(doc.pages) != len(sheets):
        raise RuntimeError(f"{per}-up: expected {len(sheets)} sheets, got {len(doc.pages)}")
    doc.write_pdf(out)
    print(f"{out.name}: {len(sheets)} sheets, scale {s:.3f}, 8.5 pt code prints at {8.5 * s:.2f} pt")


def main():
    n_pages = page_count()
    with tempfile.TemporaryDirectory() as tmp:
        svgs = []
        for p in range(1, n_pages + 1):
            svg = Path(tmp) / f"p{p:03d}.svg"
            subprocess.run(["pdftocairo", "-svg", "-f", str(p), "-l", str(p), str(SRC), str(svg)], check=True)
            svgs.append(svg)
        build(2, svgs)
        build(3, svgs)


if __name__ == "__main__":
    main()
