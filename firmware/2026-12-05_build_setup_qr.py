"""2026-12-05 QR codes for the reading clock's WiFi setup screen.

A panel is 24 x 24 pixels and a code cannot cross the gap between the panels, so each code is the smallest
QR there is: version 1, 21 x 21 modules, error correction L. That holds 17 bytes or 25 capital letters/digits.
  left panel:  WIFI:S:<AP_NAME>;;       joins the clock's access point (no password). 17 bytes, so the
                                        access point name can be at most 8 characters.
  right panel: HTTP://192.168.42.1      the setup page, for a phone that has joined but did not open it
On the panel the light modules are lit pixels and the dark ones are off, with the left over pixels of the
24 lit around the code as its quiet zone (1 on the top and left, 2 on the bottom and right).

Writes 2026-12-04_reading_clock/qr_setup.h (the access point name and both codes) and
../images/2026-12-05_setup_qr_preview.png (the two panels as they would light).

Run: python3 2026-12-05_build_setup_qr.py
"""
import os
import sys

import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

AP_NAME = "RdgClock"            # at most 8 characters, see above
AP_IP = "192.168.42.1"          # WiFi.softAPIP() of the firmware
N = 21                          # modules per side, version 1
DATA_CW, EC_CW = 19, 7          # version 1, level L
ALNUM = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ $%*+-./:"
HERE = os.path.dirname(os.path.abspath(__file__))
OUT_H = os.path.join(HERE, "2026-12-04_reading_clock", "qr_setup.h")
OUT_PNG = os.path.join(HERE, "..", "images", "2026-12-05_setup_qr_preview.png")


def gf_mul(a, b):
    r = 0
    for i in range(8):
        if (b >> i) & 1:
            r ^= a << i
    for i in range(14, 7, -1):
        if (r >> i) & 1:
            r ^= 0x11D << (i - 8)
    return r


def rs_remainder(data, n_ec):
    gen = [1]                                       # product of (x - a^i), i = 0 .. n_ec - 1, highest power first
    root = 1
    for _ in range(n_ec):
        gen = [a ^ gf_mul(b, root) for a, b in zip(gen + [0], [0] + gen)]
        root = gf_mul(root, 2)
    rem = [0] * n_ec
    for d in data:
        f = d ^ rem[0]
        rem = rem[1:] + [0]
        rem = [r ^ gf_mul(g, f) for r, g in zip(rem, gen[1:])]
    return rem


def data_bits(text):
    if all(c in ALNUM for c in text):
        bits = "0010" + format(len(text), "09b")
        for i in range(0, len(text) - 1, 2):
            bits += format(ALNUM.index(text[i]) * 45 + ALNUM.index(text[i + 1]), "011b")
        if len(text) % 2:
            bits += format(ALNUM.index(text[-1]), "06b")
        mode = "alphanumeric"
    else:
        raw = text.encode("latin-1")
        bits = "0100" + format(len(raw), "08b") + "".join(format(b, "08b") for b in raw)
        mode = "byte"
    cap = DATA_CW * 8
    if len(bits) > cap:
        sys.exit(f"ERROR: '{text}' needs {len(bits)} bits in {mode} mode; a version 1-L code holds {cap}")
    bits += "0" * min(4, cap - len(bits))
    bits += "0" * (-len(bits) % 8)
    cw = [int(bits[i:i + 8], 2) for i in range(0, len(bits), 8)]
    pad = [0xEC, 0x11]
    while len(cw) < DATA_CW:
        cw.append(pad[(len(cw) - len(bits) // 8) % 2])
    return cw, mode


MASKS = [lambda x, y: (x + y) % 2 == 0, lambda x, y: y % 2 == 0, lambda x, y: x % 3 == 0, lambda x, y: (x + y) % 3 == 0,
         lambda x, y: (x // 3 + y // 2) % 2 == 0, lambda x, y: x * y % 2 + x * y % 3 == 0,
         lambda x, y: (x * y % 2 + x * y % 3) % 2 == 0, lambda x, y: ((x + y) % 2 + x * y % 3) % 2 == 0]


def format_bits(mask):
    data = (1 << 3) | mask                          # level L is 01
    rem = data
    for _ in range(10):
        rem = (rem << 1) ^ ((rem >> 9) * 0x537)
    return ((data << 10) | rem) ^ 0x5412


def build(text):
    """21 x 21 bool array, True = dark module, [y, x]"""
    cw, mode = data_bits(text)
    cw = cw + rs_remainder(cw, EC_CW)
    dark = np.zeros((N, N), bool)
    func = np.zeros((N, N), bool)
    for cx, cy in ((3, 3), (N - 4, 3), (3, N - 4)):             # finders with their separators
        for dy in range(-4, 5):
            for dx in range(-4, 5):
                x, y = cx + dx, cy + dy
                if 0 <= x < N and 0 <= y < N:
                    d = max(abs(dx), abs(dy))
                    dark[y, x] = d != 2 and d != 4
                    func[y, x] = True
    for i in range(8, N - 8):                                   # timing
        dark[6, i] = dark[i, 6] = i % 2 == 0
        func[6, i] = func[i, 6] = True
    func[8, :9] = func[:9, 8] = func[8, N - 8:] = func[N - 8:, 8] = True   # format areas, and the dark module
    stream = "".join(format(c, "08b") for c in cw)
    i, right = 0, N - 1
    while right >= 1:
        if right == 6:
            right = 5
        for vert in range(N):
            for j in range(2):
                x = right - j
                y = N - 1 - vert if ((right + 1) & 2) == 0 else vert
                if not func[y, x] and i < len(stream):
                    dark[y, x] = stream[i] == "1"
                    i += 1
        right -= 2
    if i != len(stream):
        sys.exit(f"ERROR: placed {i} of {len(stream)} bits")

    def finish(mask):
        m = dark.copy()
        for y in range(N):
            for x in range(N):
                if not func[y, x] and MASKS[mask](x, y):
                    m[y, x] ^= True
        f = format_bits(mask)
        bit = lambda k: bool((f >> k) & 1)
        for k in range(6):
            m[k, 8] = bit(k)
        m[7, 8], m[8, 8], m[8, 7] = bit(6), bit(7), bit(8)
        for k in range(9, 15):
            m[8, 14 - k] = bit(k)
        for k in range(8):
            m[8, N - 1 - k] = bit(k)
        for k in range(8, 15):
            m[N - 15 + k, 8] = bit(k)
        m[N - 8, 8] = True
        return m

    def penalty(m):                                 # the standard's rules 1, 2 and 4 (not 3, finder look-alikes)
        p = 0
        for line in list(m) + list(m.T):
            run = 1
            for a, b in zip(line, line[1:]):
                run = run + 1 if a == b else 1
                p += 3 if run == 5 else 1 if run > 5 else 0
        same = (m[:-1, :-1] == m[1:, :-1]) & (m[:-1, :-1] == m[:-1, 1:]) & (m[:-1, :-1] == m[1:, 1:])
        p += 3 * int(same.sum())
        p += 10 * int(abs(m.mean() * 100 - 50) // 5)
        return p

    best = min(range(8), key=lambda k: penalty(finish(k)))
    return finish(best), mode, best


def main():
    if len(AP_NAME) > 8:
        sys.exit(f"ERROR: AP_NAME '{AP_NAME}' is {len(AP_NAME)} characters; the join code has room for 8")
    codes = []
    for name, text in (("QR_JOIN", f"WIFI:S:{AP_NAME};;"), ("QR_PAGE", f"HTTP://{AP_IP}")):
        m, mode, mask = build(text)
        print(f"{name}: '{text}', {mode} mode, mask {mask}, {int(m.sum())} dark modules")
        codes.append((name, text, m))
    lines = ["// Written by 2026-12-05_build_setup_qr.py. Do not edit by hand.",
             f'const char *AP_NAME = "{AP_NAME}";         // also inside QR_JOIN: change it in the script, not here',
             f"const int QR_N = {N};                       // modules per side",
             "// One row per uint32_t, bit 20 is the left column, 1 = dark module."]
    for name, text, m in codes:
        rows = [sum(int(m[y, x]) << (N - 1 - x) for x in range(N)) for y in range(N)]
        lines.append(f"const uint32_t {name}[QR_N] = {{  // {text}")
        lines.append("  " + ", ".join(f"0x{r:06X}" for r in rows))
        lines.append("};")
    with open(OUT_H, "w") as f:
        f.write("\n".join(lines) + "\n")
    print(f"wrote {OUT_H}")

    # the two panels as they would light: 24 x 24 each, code at (1, 1), light modules and the quiet zone lit
    px = 20
    fig, axes = plt.subplots(1, 2, figsize=(10, 5.2), facecolor="#111")
    for ax, (name, text, m) in zip(axes, codes):
        lit = np.ones((24, 24), bool)
        lit[1:1 + N, 1:1 + N] = ~m
        ax.imshow(np.kron(lit, np.ones((px, px))), cmap="gray", vmin=0, vmax=1, interpolation="nearest")
        ax.set_title(text, color="#ddd", fontsize=11)
        ax.axis("off")
    fig.tight_layout()
    fig.savefig(OUT_PNG, dpi=100, facecolor=fig.get_facecolor())
    print(f"wrote {os.path.normpath(OUT_PNG)}")
    # each code alone, large, with a 4 module quiet zone, for checking with a QR reader
    for name, text, m in codes:
        big = np.ones((N + 8, N + 8))
        big[4:4 + N, 4:4 + N] = ~m
        plt.imsave(os.path.join(HERE, "..", "images", f"2026-12-05_setup_{name.lower()}.png"), np.kron(big, np.ones((12, 12))), cmap="gray", vmin=0, vmax=1)


if __name__ == "__main__":
    main()
