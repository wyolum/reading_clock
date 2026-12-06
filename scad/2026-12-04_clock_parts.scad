// ============================================================================
// 2026-12-04 The reading clock stack, one part at a time in its assembled
// position, for the 3D viewer (2026-12-04_build_clock_viewer.py). Geometry and
// numbers as in 2026-12-04_clock_stack.scad: two carriers edge to edge, tiles
// on 10 mm posts, cell dividers, 20 mm standoffs, one 6 mm clear face.
// z = 0 is the carriers' back face, +z toward the viewer of the clock.
//
// Export: openscad -D 'which="face"' -o face.stl this.scad
// ============================================================================
use <../../LightBoxUltim8x8/scad/2026-11-15_lightbox.scad>
use <../../LightBoxUltim8x8/scad/2026-12-02_cell_dividers.scad>

which = "carrier";

BOARD   = 208;
CORNER_R = 4;
ROD_C   = 98;
BACK_T  = 1.6;
TILE_POST = 10;
TILE_PCB_T = 1.6;
GAP     = 20;
FACE_T  = 6;
PITCH   = 7.62;
N_LED   = 24;
TIME_ROWS = 17;
COLON_ROWS = 3;
COLON_SIDE = 2 * PITCH;
HOLE_D  = 3.5;
PICO_Y  = -38.1;                // as on the carrier; the Pico is on the left panel seen from the front

Z_TILE = BACK_T + TILE_POST;
Z_FACE = BACK_T + GAP;
PANELS = [-BOARD / 2, BOARD / 2];

function standoffs(cx) = [for (dx = [-1, 0, 1], dy = [-1, 0, 1])
    if (!(dx == 0 && dy == 0) && !(dy == 0 && dx == (cx < 0 ? 1 : -1))) [cx + dx * ROD_C, dy * ROD_C]];

module both() { for (cx = PANELS) translate([cx, 0, 0]) children(); }

if (which == "carrier") both() carrier_pcb();
else if (which == "posts") both() pcb_posts();
else if (which == "standoffs")
    for (cx = PANELS, p = standoffs(cx)) translate([p[0], p[1], BACK_T]) cylinder(d = 5.5 / cos(30), h = GAP, $fn = 6);
else if (which == "tile_pcb") both() translate([0, 0, Z_TILE]) tiles(led = false);
else if (which == "tile_led") both() translate([0, 0, Z_TILE]) tiles(pcb = false);
else if (which == "dividers") both() translate([0, 0, Z_TILE + TILE_PCB_T]) dividers();
else if (which == "face")
    translate([0, 0, Z_FACE]) linear_extrude(FACE_T) difference() {
        offset(CORNER_R) square([2 * BOARD - 2 * CORNER_R, BOARD - 2 * CORNER_R], center = true);
        for (cx = PANELS, p = standoffs(cx)) translate(p) circle(d = HOLE_D, $fn = 24);
    }
else if (which == "colon") {    // the engraving, on the back of the face
    mid = N_LED * PITCH / 2 - TIME_ROWS / 2 * PITCH;
    for (s = [-1, 1]) translate([0, mid + s * COLON_ROWS * PITCH, Z_FACE - 0.3])
        linear_extrude(0.3) square(COLON_SIDE, center = true);
}
else if (which == "pico")       // Pico 2 W on 8.5 mm sockets behind the left carrier, sizes approximate
    translate([-BOARD / 2, 0, 0]) {
        translate([-90.5, PICO_Y - 10.5, -12]) cube([51, 21, 1]);
        for (s = [-1, 1]) translate([-90.5 + 1.4, PICO_Y + s * 8.89 - 1.27, -11]) cube([48.26, 2.54, 11]);
    }
else if (which == "wires")      // clock, data, ground from the left carrier's last tile to the right carrier's first: a sketch
    for (k = [0 : 2]) translate([-30, -70 - 4 * k, -3]) cube([60, 1.5, 1.5]);
else assert(false, str("unknown part: ", which));
