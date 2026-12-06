"""2026-12-05 Mockup: a small weather block on the reading clock in Clock mode. Static picture, nothing fetched.

Partly cloudy, 70 degrees, drawn on the 48 x 24 pixel face (two 24 x 24 panels, 3.3 pixel gap).
  A: under the hours, where Justin first put it. The engraved "Now Reading:" label is in the frost there.
  B: under the minutes, in place of the seconds.
Time digits are the Blocky font; small digits are the firmware's 3 x 5 font.

Run: python3 2026-12-05_weather_mockup.py   -> 2026-12-05_weather_mockup.png
"""
import importlib.util
import os

import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location("fonts", os.path.join(HERE, "..", "firmware", "2026-12-05_build_digit_fonts.py"))
fonts = importlib.util.module_from_spec(spec)
spec.loader.exec_module(fonts)

PW, DH, GAP = 24, 24, 3.3
SMALL = {"0": "111101101101111", "1": "010110010010111", "2": "111001111100111", "3": "111001111001111",
         "4": "101101111001001", "5": "111100111001111", "6": "111100111101111", "7": "111001001001001",
         "8": "111101111101111", "9": "111101111001111"}
WHITE, SUN, CLOUD = (1.0, 0.93, 0.8), (1.0, 0.75, 0.0), (0.75, 0.85, 1.0)
ICON = [".YY....",          # partly cloudy: sun behind a cloud, 7 x 5
        "YYYWW..",
        "YYWWWW.",
        ".WWWWWW",
        ".WWWWWW"]


def face(weather_x0, seconds):
    """48 x 24 x 3 picture; weather block starting at column weather_x0 on rows 19 to 23"""
    img = np.zeros((DH, 2 * PW, 3))
    for k, d in enumerate((1, 0, 4, 2)):                    # 10:42
        x0 = (k // 2) * PW + (k % 2) * 13
        img[0:17, x0:x0 + 11][fonts.blocky(d)] = WHITE

    def small(ch, x, y=19, color=WHITE):
        for i, c in enumerate(SMALL[ch]):
            if c == "1":
                img[y + i // 3, x + i % 3] = color
        return x + 4

    if seconds:
        x = PW + 7
        img[20, x] = img[22, x] = WHITE                     # small colon
        x = small("3", x + 2)
        small("7", x)
    x = weather_x0
    for r, row in enumerate(ICON):
        for c, ch in enumerate(row):
            if ch != ".":
                img[19 + r, x + c] = SUN if ch == "Y" else CLOUD
    x = small("7", x + 9)
    x = small("0", x)
    img[19:21, x:x + 2] = WHITE                             # degree mark, 2 x 2
    return img


def draw(ax, img, title, label):
    ax.set_facecolor("#111")
    for y in range(DH):
        for x in range(2 * PW):
            gx = x + (GAP if x >= PW else 0)
            lit = img[y, x].any()
            ax.add_patch(plt.Rectangle((gx + 0.06, y + 0.06), 0.88, 0.88, color=img[y, x] if lit else (0.13, 0.13, 0.13)))
    for cy in (6.5, 12.5):                                   # the engraved colon squares in the gap
        ax.add_patch(plt.Rectangle((PW + GAP / 2 - 1.1, cy - 1.1), 2.2, 2.2, color="#777"))
    if label:
        ax.text(PW - 0.6, 21.5, "Now Reading:", color="#bbb", fontsize=17, fontweight="bold", ha="right", va="center", alpha=0.75)
    ax.set_xlim(-0.5, 2 * PW + GAP + 0.5)
    ax.set_ylim(DH + 0.5, -0.5)
    ax.set_aspect("equal")
    ax.set_xticks([])
    ax.set_yticks([])
    ax.set_title(title, color="#ddd", fontsize=11, loc="left")


fig, axes = plt.subplots(2, 1, figsize=(11, 11), facecolor="#111")
draw(axes[0], face(2, True), "A: weather under the hours, seconds under the minutes. Grey text: where the engraved label sits.", True)
draw(axes[1], face(PW + 2, False), "B: weather under the minutes, in place of the seconds. Label area stays dark.", True)
fig.tight_layout()
out = os.path.join(HERE, "2026-12-05_weather_mockup.png")
fig.savefig(out, dpi=100, facecolor=fig.get_facecolor())
print("wrote", out)
