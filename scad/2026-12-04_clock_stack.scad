// ============================================================================
// 2026-12-04 Reading clock stack: two 3x3 ULTiM8x8 carriers edge to edge behind
// one 6 mm clear face. A picture of the stack, not a part to print.
//
// Back to front (z = 0 at the carriers' back face, +z toward the viewer):
//   carrier PCB 1.6 | 10 mm tile posts | tile PCB 1.6 | LED 1.4 |
//   cell dividers (walls from the LED tops to 0.3 short of the face) |
//   20 mm standoffs carrier to face (7 per carrier: the mid-side hole next to
//   the seam is left empty, it is under the colon) | face 6.
// LED top to face back = 20 - 10 - 1.6 - 1.4 = 7.0, as on the light box, so
// the light box dividers fit unchanged. Face front to carrier back = 27.6.
//
// Render: openscad -o out.png --imgsize=1800,1100 -D EXPLODE=30 this.scad
//         (preview mode, so the colors show; EXPLODE=0 is the assembled stack)
// ============================================================================
use <../../LightBoxUltim8x8/scad/2026-11-15_lightbox.scad>
use <../../LightBoxUltim8x8/scad/2026-12-02_cell_dividers.scad>

EXPLODE = 30;                   // gap opened between layers, 0 = assembled

BOARD   = 208;
CORNER_R = 4;
ROD_C   = 98;
BACK_T  = 1.6;
TILE_POST = 10;
TILE_PCB_T = 1.6;
GAP     = 20;                   // standoffs, carrier front to face back
FACE_T  = 6;
PITCH   = 7.62;
N_LED   = 24;
TIME_ROWS = 17;                 // as in 2026-12-04_build_face.py
COLON_ROWS = 3;
COLON_SIDE = 2 * PITCH;
HOLE_D  = 3.5;

Z_TILE = BACK_T + TILE_POST;            // 11.6 tile PCB back
Z_FACE = BACK_T + GAP;                  // 21.6 face back
PANELS = [-BOARD / 2, BOARD / 2];       // carrier centers

// standoff positions on the carrier centered at x = cx: all eight perimeter
// holes except the mid-side one next to the seam
function standoffs(cx) = [for (dx = [-1, 0, 1], dy = [-1, 0, 1])
    if (!(dx == 0 && dy == 0) && !(dy == 0 && dx == (cx < 0 ? 1 : -1))) [cx + dx * ROD_C, dy * ROD_C]];

module face2d() {
    difference() {
        offset(CORNER_R) square([2 * BOARD - 2 * CORNER_R, BOARD - 2 * CORNER_R], center = true);
        for (cx = PANELS, p = standoffs(cx)) translate(p) circle(d = HOLE_D, $fn = 24);
    }
}

// colon squares: y measured up from the face center
module colon2d() {
    mid = N_LED * PITCH / 2 - TIME_ROWS / 2 * PITCH;
    for (s = [-1, 1]) translate([0, mid + s * COLON_ROWS * PITCH]) square(COLON_SIDE, center = true);
}

e = EXPLODE;
// layer 0: carriers, tile posts, standoffs, Pico on the back of the left one
for (cx = PANELS) translate([cx, 0, 0]) {
    color([0.93, 0.93, 0.9]) carrier_pcb();
    color([0.75, 0.75, 0.75]) pcb_posts();
}
color([0.8, 0.65, 0.2]) for (cx = PANELS, p = standoffs(cx))
    translate([p[0], p[1], BACK_T]) cylinder(d = 5.5 / cos(30), h = GAP, $fn = 6);
// layer 1: tiles
for (cx = PANELS) translate([cx, 0, Z_TILE + e]) tiles();
// layer 2: cell dividers, one per carrier
color([0.97, 0.97, 0.97]) for (cx = PANELS) translate([cx, 0, Z_TILE + TILE_PCB_T + 2 * e]) dividers();
// layer 3: face, with the engraved colon on its back
color([1, 1, 1]) translate([0, 0, Z_FACE + 3 * e - 0.2]) linear_extrude(0.2) colon2d();
color([0.7, 0.85, 0.95, 0.3]) translate([0, 0, Z_FACE + 3 * e]) linear_extrude(FACE_T) face2d();

echo(str("face front to carrier back = ", Z_FACE + FACE_T, " mm; LED top to face back = ",
         GAP - TILE_POST - TILE_PCB_T - 1.4, " mm; standoffs = ", len(standoffs(-104)) + len(standoffs(104))));
