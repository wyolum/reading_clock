"""2026-12-05 Measure and draw the WyoBean wall hanger (wyolum/ultim8x8, arduino/WyoBean/enclosure/hanger.stl).

Prints the bounding box, the z levels, and every loop of vertical wall (holes, slot, outline) with a circle fit.
Writes 2026-12-05_wyobean_hanger.png: top view with dimensions and an oblique view.

Run: python3 -I 2026-12-05_wyobean_hanger.py ../stl/wyobean_hanger.stl
"""
import os
import sys

import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d.art3d import Poly3DCollection

if len(sys.argv) != 2:
    sys.exit("usage: 2026-12-05_wyobean_hanger.py path/to/hanger.stl")
raw = open(sys.argv[1], "rb").read()
n = int(np.frombuffer(raw, "<u4", 1, 80)[0])
if len(raw) != 84 + 50 * n:
    sys.exit(f"ERROR: not a binary STL: {len(raw)} bytes, header says {n} triangles")
rec = np.frombuffer(raw, np.dtype([("n", "<f4", 3), ("v", "<f4", (3, 3)), ("a", "<u2")]), n, 84)
tri = rec["v"].astype(float)                       # n x 3 x 3
lo, hi = tri.reshape(-1, 3).min(0), tri.reshape(-1, 3).max(0)
print(f"{n} triangles; bounding box {np.round(hi - lo, 3)} mm, from {np.round(lo, 3)} to {np.round(hi, 3)}")
print("z levels:", np.unique(np.round(tri[:, :, 2], 3)))

nrm = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
nrm /= np.linalg.norm(nrm, axis=1)[:, None]
wall = np.abs(nrm[:, 2]) < 1e-3                    # vertical faces
# loops: connected sets of wall triangles, joined where they share an (x, y) point
key = {}
parent = list(range(n))
def find(i):
    while parent[i] != i:
        parent[i] = parent[parent[i]]
        i = parent[i]
    return i
for i in np.nonzero(wall)[0]:
    for p in tri[i]:
        k = (round(p[0], 3), round(p[1], 3))
        if k in key:
            parent[find(i)] = find(key[k])
        else:
            key[k] = i
groups = {}
for i in np.nonzero(wall)[0]:
    groups.setdefault(find(i), []).append(i)
circles = []
print("vertical wall loops (x, y of center, diameter, fit error, z range):")
for g in groups.values():
    pts = tri[g].reshape(-1, 3)
    xy = np.unique(np.round(pts[:, :2], 3), axis=0)
    A = np.column_stack([2 * xy, np.ones(len(xy))])
    sol = np.linalg.lstsq(A, (xy ** 2).sum(1), rcond=None)[0]
    c, r = sol[:2], np.sqrt(sol[2] + sol[:2] @ sol[:2])
    err = np.abs(np.linalg.norm(xy - c, axis=1) - r).max()
    kind = "circle" if err < 0.02 and len(xy) >= 8 else "not a circle"
    span = xy.max(0) - xy.min(0)
    print(f"  {kind:12s} center ({c[0]:8.3f}, {c[1]:8.3f}) d {2 * r:7.3f} err {err:6.3f}  "
          f"z {pts[:, 2].min():.2f} to {pts[:, 2].max():.2f}  extent {span[0]:.2f} x {span[1]:.2f}  {len(xy)} points")
    if kind == "circle":
        circles.append((c, 2 * r))
cs = np.array([c for c, d in circles])
if len(cs) > 1:
    print("center to center distances between round holes:")
    for i in range(len(cs)):
        for j in range(i + 1, len(cs)):
            d = cs[j] - cs[i]
            print(f"  {i} to {j}: dx {d[0]:8.3f} dy {d[1]:8.3f} dist {np.hypot(*d):7.3f}")

fig = plt.figure(figsize=(13, 6))
ax = fig.add_subplot(1, 2, 1)
for t in tri[wall]:
    ax.plot(t[[0, 1, 2, 0], 0], t[[0, 1, 2, 0], 1], color="k", lw=0.6)
for i, (c, d) in enumerate(circles):
    ax.annotate(f"{i}: d {d:.2f}\n({c[0]:.2f}, {c[1]:.2f})", c, fontsize=7, color="C3", ha="center", va="center")
ax.set_aspect("equal")
ax.set_xlabel("x (mm)")
ax.set_ylabel("y (mm)")
ax.set_title("WyoBean hanger, top view: vertical walls, round holes numbered")
ax.grid(alpha=0.3)
ax3 = fig.add_subplot(1, 2, 2, projection="3d")
light = np.array([0.3, -0.5, 0.8]); light /= np.linalg.norm(light)
shade = 0.35 + 0.65 * np.abs(nrm @ light)
ax3.add_collection3d(Poly3DCollection(tri, facecolors=np.outer(shade, [0.45, 0.6, 0.9]), edgecolors="none"))
ax3.set_xlim(lo[0], hi[0]); ax3.set_ylim(lo[1], hi[1]); ax3.set_zlim(lo[2], hi[2])
ax3.set_box_aspect(hi - lo)
ax3.view_init(elev=40, azim=-70)
ax3.set_title(f"bounding box {hi[0] - lo[0]:.1f} x {hi[1] - lo[1]:.1f} x {hi[2] - lo[2]:.1f} mm")
fig.tight_layout()
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "2026-12-05_wyobean_hanger.png")
fig.savefig(out, dpi=120)
print("wrote", out)
