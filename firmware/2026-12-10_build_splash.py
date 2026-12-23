"""Build splash_font.h: the power-up scroll, "Division Street: America" in italics, 24 pixels tall.

Times New Roman, the title in italics and the rest upright, on one baseline, as a bitmap font: every pixel is
on or off, with no grey edge pixels. (A first version kept the grey edges; moving across the LEDs at full
brightness they shimmered. Justin, 2026-12-10: "bitmap font".) The words are drawn large, reduced so that the
top of the tallest letter to the bottom of the y fills the 24 rows of the display, and a pixel is on when at
least THRESHOLD / 255 of its square is ink. 80 keeps the stems two pixels wide; drawing the font directly at
this size with its own hinting gave one-pixel hairlines. Also writes a preview PNG, 10 screen pixels per LED.

Usage: python 2026-12-10_build_splash.py
"""
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

FONTS = "/System/Library/Fonts/Supplemental/"
PARTS = [("Division Street: America", "Times New Roman Italic.ttf")]   # Justin 2026-12-10: remove ", by Studs Terkel"
TEXT = "".join(t for t, _ in PARTS)
ROWS = 24
BIG = 400          # drawing size before the reduction, pixels
PART_GAP = 0.06    # extra space between the parts, in font sizes: the italic a leans over the comma without it
THRESHOLD = 80
HERE = Path(__file__).parent
OUT = HERE / "2026-12-04_reading_clock" / "splash_font.h"
PREVIEW = HERE / "2026-12-10_splash_preview.png"

fonts = [ImageFont.truetype(FONTS + f, BIG) for _, f in PARTS]
width = int(sum(f.getlength(t) for (t, _), f in zip(PARTS, fonts))) + 3 * BIG
img = Image.new("L", (width, 3 * BIG), 0)
draw = ImageDraw.Draw(img)
x = float(BIG)
for k, ((t, _), f) in enumerate(zip(PARTS, fonts)):
    if k:
        x += BIG * PART_GAP
    draw.text((x, 2 * BIG), t, font=f, fill=255, anchor="ls")   # left end, on the baseline
    x += f.getlength(t)
ink = np.argwhere(np.array(img) > 0)
top, left = ink.min(axis=0)
bottom, right = ink.max(axis=0) + 1
img = img.crop((left, top, right, bottom))
cols = round(img.width * ROWS / img.height)
grey = np.array(img.resize((cols, ROWS), Image.BOX))          # each pixel: the share of its square that is ink
if grey.shape != (ROWS, cols):
    raise SystemExit(f"ERROR: reduced image is {grey.shape}, expected {(ROWS, cols)}")
a = ((grey >= THRESHOLD) * 255).astype(np.uint8)

lines = [
    f'// "{TEXT}" in Times New Roman (the title in italics), {ROWS} rows by {cols} columns, each pixel 0 (off) or 255 (on).',
    "// Written by 2026-12-10_build_splash.py; do not edit by hand.",
    f"const int SPLASH_W = {cols};",
    f"const uint8_t SPLASH_PX[{ROWS}][{cols}] = {{",
]
for r in range(ROWS):
    lines.append("  {" + ",".join(str(v) for v in a[r]) + "},")
lines.append("};")
OUT.write_text("\n".join(lines) + "\n")

big = np.kron(a, np.ones((10, 10), dtype=np.uint8))
big[::10, :] = np.minimum(big[::10, :], 40)      # dark lines between LEDs
big[:, ::10] = np.minimum(big[:, ::10], 40)
Image.fromarray(big).save(PREVIEW)
print(f"{OUT.name}: {ROWS} x {cols}; preview {PREVIEW.name}")
