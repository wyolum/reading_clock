// ============================================================================
// 2026-12-05 Spine for the reading clock: one printed bar down the back, along
// the seam, that ties the two ULTiM8x8 carrier boards together so they stay
// flat and rigid with the face off.
//
// View and axes: the BACK of the clock, as you look at it to fit the bar.
// x across (seam at x = 0), y up, z = 0 on the boards' back face, +z toward
// you. The carriers are 208 square, edge to edge, centers at x = -104, +104.
//
// Screws: the six perimeter holes beside the seam, (+/-6, -98), (+/-6, 0),
// (+/-6, 98). These are the boards' unplated mounting holes. The four at the
// corners already hold the face standoffs (screw from the back): the spine
// goes under those screw heads, with screws 2.5 longer. The two at y = 0 are
// empty (no standoff there, it would sit behind the colon): screw and nut.
// It does NOT use any tile screw: those carry the tiles' power.
//
// Clearances, all from keeping the bar within 13 of the seam:
//   tile screw heads   nearest column 20.18 from the seam, head edge 17.2
//   hangers            WyoBean pattern on a tile's holes, on the two top corner
//                      tiles (Justin, 2026-12-07). Even on a tile next to the
//                      seam the hanger's edge would be 16.37 from the seam.
//   Pico               at a board's outer edge on the board that has one. The
//                      other board has the empty Pico footprint 13.5 from the
//                      seam, so even a Pico fitted there is cleared.
//   supply parts       J2, F1, C1, D4 are at each board's center, 85 away
//   wires across seam  tunnels under the bar at every tile hole row
//   wall               the bar itself is 8.0 tall. A foot at each end (added
//                      2026-12-07) stands FOOT_H = 22 off the board, the same as
//                      the jack bracket and the standoff hangers, so the seam
//                      rests on the wall too. The end screws go down through
//                      the feet: their counterbores are 19.5 deep.
//
// Print: as modeled, board side on the bed, so the layers run along its
// length. No supports: the tunnel roofs are 45 degree chamfers with a 6 mm
// bridge. Fits a 270 bed lying along one axis (206 long).
//
// Export: openscad -o ../stl/spine.stl 2026-12-05_spine.scad
// Picture: openscad -o out.png -D 'part="assembly"' 2026-12-05_spine.scad
// ============================================================================
part = "spine";                 // spine | assembly
use <2026-12-07_corner_foot.scad>

// the boards, from the carrier's build script
BOARD   = 208;
ROD_C   = 98;                   // perimeter holes at +/-98 from a board's center
TILE    = 60.96;
HOLE_OUT = 22.86;               // tile holes: outer square (5V, GND) and
HOLE_IN  = 7.62;                // inner square (clock, data)
SEAM_X  = BOARD / 2 - ROD_C;    // 6: seam to the nearest perimeter hole column

// the spine
HALF_W  = 13;                   // half width; see the clearance list above
LEN     = 206;                  // 1 short of the board edge at each end
DECK_T  = 4.5;                  // the flat bar
RIB_H   = 3.5;                  // ribs above the deck: total 8.0
MID_RIB_W  = 4.5;               // the rib down the middle, between the two screw columns
EDGE_RIB_W = 3.5;               // one along each edge: they carry the bar over the tunnels,
                                // where the deck is only TUNNEL roof thick
SCREW_D = 3.6;                  // M3 clearance, a little loose so both boards' holes line up
HEAD_D  = 6.5;                  // counterbore for an M3 pan or socket head
FLOOR_T = 2.5;                  // plastic left under a screw head
SCREW_Y = [-ROD_C, 0, ROD_C];
// tunnels for wires across the seam: one at every row of tile holes, except the
// two rows at +/-7.62, which are under the middle screws and carry no seam wire
TUNNEL_Y = [for (r = [-1, 0, 1], o = [-HOLE_OUT, -HOLE_IN, HOLE_IN, HOLE_OUT])
            if (abs(r * TILE + o) > 10) r * TILE + o];
TUNNEL_W = 9;                   // along the bar
TUNNEL_H = 3.0;                 // leaves a 1.5 roof
TUNNEL_CH = 1.5;                // 45 degree chamfer at the roof corners
FOOT_H  = 22;                   // feet at both ends: jack bracket TAB_H, and the standoff hanger's wall face
FOOT_L  = 14;                   // along the bar, from the end: stops 0.7 short of the nearest tunnel
END_CH  = 2;                    // chamfer on the bar's four vertical corners
eps = 0.01;

assert(DECK_T + RIB_H <= FOOT_H, "bar taller than its feet");
assert(LEN / 2 - FOOT_L >= max(TUNNEL_Y) + TUNNEL_W / 2, "foot runs over a wire tunnel");
assert(LEN / 2 - ROD_C - HEAD_D / 2 >= 1.5, "end wall beside the counterbore under 1.5");
assert(SEAM_X + HEAD_D / 2 <= HALF_W - EDGE_RIB_W + eps, "counterbore runs into the edge rib");
assert(SEAM_X - HEAD_D / 2 >= MID_RIB_W / 2 - eps, "counterbore runs into the middle rib");

module outline() {
    hull() for (sx = [-1, 1], sy = [-1, 1])
        translate([sx * (HALF_W - END_CH), sy * (LEN / 2 - END_CH)]) circle(END_CH, $fn = 4);
}

// tunnel cross-section in (y, z), swept across the bar in x
module tunnel(y) {
    translate([0, y, 0]) rotate([90, 0, 90]) linear_extrude(2 * HALF_W + 2, center = true)
        polygon([[-TUNNEL_W / 2, -eps], [TUNNEL_W / 2, -eps], [TUNNEL_W / 2, TUNNEL_H - TUNNEL_CH],
                 [TUNNEL_W / 2 - TUNNEL_CH, TUNNEL_H], [-TUNNEL_W / 2 + TUNNEL_CH, TUNNEL_H],
                 [-TUNNEL_W / 2, TUNNEL_H - TUNNEL_CH]]);
}

module spine() {
    difference() {
        union() {
            linear_extrude(DECK_T) outline();
            intersection() {
                linear_extrude(DECK_T + RIB_H) outline();
                union() {
                    translate([-MID_RIB_W / 2, -LEN / 2, 0]) cube([MID_RIB_W, LEN, DECK_T + RIB_H]);
                    for (s = [-1, 1]) translate([s * (HALF_W - EDGE_RIB_W / 2) - EDGE_RIB_W / 2, -LEN / 2, 0])
                        cube([EDGE_RIB_W, LEN, DECK_T + RIB_H]);
                }
            }
            // a foot at each end, full width, up to the wall
            intersection() {
                linear_extrude(FOOT_H) outline();
                for (s = [-1, 1]) translate([-HALF_W, s * (LEN / 2 - FOOT_L / 2) - FOOT_L / 2, 0])
                    cube([2 * HALF_W, FOOT_L, FOOT_H]);
            }
        }
        for (y = TUNNEL_Y) tunnel(y);
        for (s = [-1, 1], y = SCREW_Y) translate([s * SEAM_X, y, 0]) {
            translate([0, 0, -eps]) cylinder(d = SCREW_D, h = DECK_T + 2 * eps, $fn = 32);
            translate([0, 0, FLOOR_T]) cylinder(d = HEAD_D, h = FOOT_H, $fn = 48);
        }
    }
}

// ---- what is around it, for the picture only ----
PCB_T = 1.6;
module board(cx) {
    color([0.1, 0.35, 0.2]) translate([cx, 0, -PCB_T]) linear_extrude(PCB_T) difference() {
        offset(4) square(BOARD - 8, center = true);
        for (dx = [-1, 0, 1], dy = [-1, 0, 1]) if (dx != 0 || dy != 0)
            translate([dx * ROD_C, dy * ROD_C]) circle(d = 3.2, $fn = 20);
    }
    // tile screw heads: 8 per tile
    color([0.75, 0.75, 0.78]) for (c = [-1, 0, 1], r = [-1, 0, 1], o = [HOLE_OUT, HOLE_IN], sx = [-1, 1], sy = [-1, 1])
        translate([cx + c * TILE + sx * o, r * TILE + sy * o, 0]) cylinder(d = 5.6, h = 2.2, $fn = 20);
    // supply parts at the board's center, below the middle
    color([0.2, 0.2, 0.2]) translate([cx - 19.3, -42.2, 0]) cube([38.6, 23.5, 12]);
}
// the Pico's place, 51 x 21, on a board centered at cx: at that board's right edge in this view
module pico(cx, fitted) {
    color(fitted ? [0.1, 0.5, 0.3] : [0.9, 0.8, 0.2, 0.5])
        translate([cx + 39.5, -38.1 - 10.5, 0]) cube([51, 21, fitted ? 13 : 0.3]);
}
// a hanger on the tile at column c, row r of the board centered at cx
module hanger(cx, c, r) {
    color([0.85, 0.45, 0.1]) translate([cx + c * TILE, r * TILE + HOLE_IN, 0]) import("../stl/wyobean_hanger_standoff.stl");
}

if (part == "spine") spine();
else if (part == "assembly") {
    for (cx = [-BOARD / 2, BOARD / 2]) board(cx);
    pico(BOARD / 2, true);                  // the Pico, at the outer edge of the first board
    pico(-BOARD / 2, false);                // the other board's empty Pico footprint, beside the seam
    for (s = [-1, 1]) hanger(s * BOARD / 2, s, 1);      // hangers on the two top corner tiles
    color([0.95, 0.95, 0.92]) spine();
    // bottom outer corners: the jack bracket on the right, by the Pico, and the corner foot (its mirror, no hole) on the left
    color([0.3, 0.5, 0.85]) translate([BOARD / 2, 0, 0]) mirror([1, 0, 0]) foot_shape(true);
    color([0.95, 0.95, 0.92]) translate([-BOARD / 2, 0, 0]) corner_foot();
    // example wires across the seam at one tile row: 5V and GND
    color([0.8, 0.1, 0.1]) translate([-20.18, HOLE_OUT, 1.2]) rotate([0, 90, 0]) cylinder(d = 2.2, h = 40.36, $fn = 16);
    color([0.1, 0.1, 0.1]) translate([-20.18, -HOLE_OUT, 1.2]) rotate([0, 90, 0]) cylinder(d = 2.2, h = 40.36, $fn = 16);
} else assert(false, str("unknown part: ", part));

echo(str("spine ", 2 * HALF_W, " x ", LEN, " x ", DECK_T + RIB_H, " mm, feet to ", FOOT_H, "; tunnels at y = ", TUNNEL_Y));
