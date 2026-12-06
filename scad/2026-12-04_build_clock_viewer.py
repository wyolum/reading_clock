"""2026-12-04 Build the rotatable viewer of the reading clock stack: two carriers,
tiles, cell dividers, standoffs and the clear face, with an explode slider.

Exports each part from OpenSCAD (headless) into a work folder, then fills a
copy of the light box viewer template adjusted for this view. The export and
mesh helpers come from the light box's 2026-12-03_build_rear_viewer.py.

Usage: python3 2026-12-04_build_clock_viewer.py WORK_DIR OUT_HTML
"""
import base64
import importlib.util
import json
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
BOX_SCAD = os.path.join(HERE, "..", "..", "LightBoxUltim8x8", "scad")
spec = importlib.util.spec_from_file_location("rear", os.path.join(BOX_SCAD, "2026-12-03_build_rear_viewer.py"))
rear = importlib.util.module_from_spec(spec)
spec.loader.exec_module(rear)

PARTS_SCAD = os.path.join(HERE, "2026-12-04_clock_parts.scad")

# name, label, color, opacity, explode rank (back is negative, front positive)
PARTS = [
    ("pico", "Pico 2 W (approx.)", "#3fae5f", 1.0, -1),
    ("wires", "Crossover wires (sketch)", "#c0392b", 1.0, -1),
    ("carrier", "Carrier PCBs", "#e9ebe4", 1.0, 0),
    ("posts", "Tile posts, 10 mm", "#a8adb5", 1.0, 0),
    ("standoffs", "Face standoffs, 20 mm", "#c9a13a", 1.0, 0),
    ("tile_pcb", "LED tiles", "#14532d", 1.0, 1),
    ("tile_led", "LED tiles", "#f4f4ee", 1.0, 1),
    ("dividers", "Cell dividers", "#fbfbf7", 1.0, 2),
    ("colon", "Engraved colon", "#ffffff", 1.0, 3),
    ("face", "Clear face, 6 mm", "#bfe3f2", 0.28, 3),
]

# (old, new) edits to the 2026-11-15 template; each old text must occur exactly once
EDITS = [
    ("<title>ULTiM8x8 Light Box</title>", "<title>Reading Clock Stack</title>"),
    ("<h1>ULTiM8x8 Light Box</h1>", "<h1>Reading Clock Stack</h1>"),
    ("208 &times; 208 &times; 87 mm &middot; 3&times;3 tiles, 576 LEDs",
     "416 &times; 208 &times; 27.6 mm &middot; two panels, 1152 LEDs"),
    ('max="40" step="1" value="0"', 'max="40" step="1" value="18"'),
    ("var CENTER = new THREE.Vector3(0, 0, 18);   // mid-depth of the 87 mm stack",
     "var CENTER = new THREE.Vector3(0, 0, 35);"),
    ("""  var artGeo = new THREE.BufferGeometry();
  artGeo.setAttribute('position', new THREE.BufferAttribute(floats(data.art.pos), 3));
  var artMat = new THREE.LineBasicMaterial({ color: 0x2b3440 });
  var art = new THREE.LineSegments(artGeo, artMat);
  art.renderOrder = 3;
  track(data.art.label, null, art, data.art.rank);
""", ""),
    ("    artMat.color.set(token('--ink') || '#1b2430');\n", ""),
    ("p.name === 'standoffs' ? 0.6 : 0.0", "/^(standoffs|posts)/.test(p.name) ? 0.6 : 0.0"),
    ("var dist = 620 * Math.max(1, 0.9 / camera.aspect);", "var dist = 1050 * Math.max(1, 0.9 / camera.aspect);"),
]


def main():
    if len(sys.argv) != 3:
        rear.fail(__doc__)
    work, out_html = sys.argv[1:]
    os.makedirs(work, exist_ok=True)
    parts, n_tri = [], 0
    for name, label, color, opacity, rank in PARTS:
        stl = os.path.join(work, name + ".stl")
        rear.export(PARTS_SCAD, [f'which="{name}"'], stl)
        v = rear.read_stl(stl)
        n_tri += len(v) // 3
        print(f"{name:10s} z {v[:, 2].min():7.2f} .. {v[:, 2].max():6.2f}  {len(v) // 3} triangles")
        pos = base64.b64encode(np.ascontiguousarray(v, dtype="<f4").tobytes()).decode()
        parts.append(dict(name=name, label=label, color=color, opacity=opacity, rank=rank, pos=pos))
    html = open(os.path.join(BOX_SCAD, "2026-11-15_viewer_template.html")).read()
    for old, new in EDITS:
        if html.count(old) != 1:
            rear.fail(f"template edit does not match exactly once: {old[:60]!r}")
        html = html.replace(old, new)
    html = html.replace("__DATA__", json.dumps(dict(parts=parts)))
    open(out_html, "w").write(html)
    print(f"{len(parts)} meshes, {n_tri} triangles, {len(html) / 1e6:.2f} MB -> {out_html}")


if __name__ == "__main__":
    main()
