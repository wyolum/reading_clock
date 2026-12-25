// ============================================================================
// 2026-12-25 Loupe holder for the reading clock, version 4. Replaces
// 2026-12-25_loupe_holder_v3.scad.
//
// New in version 4. Justin, 2026-12-25: "the hole should capture the
// standoff... not attach to the back".
// - A tab slips into the 20 gap between the board and the acrylic, and the
//   middle side standoff passes through its hole. Nothing touches the back of
//   the board, and no extra screw or washer is used.
// - The hole is round, so the holder is free to turn until its flat side meets
//   the edge of the acrylic. That edge takes the turning, 28 below the standoff
//   (LEVER), and the standoff only gets a straight sideways push. A hex hole
//   would pass the turning into the standoff and its screws.
// - The back opening is 26 wide at the top (was 20).
//
// The standoff: MEASURE ONE and set POST_D. The clock's photos show it round
// and about 5 wide. The clock's model draws it as a 5.5 hex, 6.35 across its
// corners. POST_D is the widest size across; the shape here works up to 6.5.
//
// Fitting, with the acrylic left on: take out the two M3 screws of the middle
// side standoff, front and back, and slide the standoff out. Put it in the
// holder's hole, slide both back in from the side, and refit the two screws.
// Push the holder toward the clock while you tighten them.
//
// Same shape as the 3D Builds design "Loupe holder for the reading clock".
//
// Axes in this file: x = 0 at the standoff, + away from the clock; y = 0 on the
// board's back face, + toward the wall; z up, 0 at the standoff. In the axes of
// 2026-12-05_spine.scad: (-202 - x, z, y).
//
// Right side as you face the clock.
// Print: as exported, upside down, ring's top on the bed. No supports.
// Export: openscad -o loupe_holder.stl 2026-12-25_loupe_holder_v4.scad
// ============================================================================
part = "print";                 // print | placed | contact | hole (the last two are pictures)

// ---- MEASURE before printing ----
LOUPE_BODY_D = 26.9;            // 1.06 in in the listing
POST_D       = 5;               // standoff, widest across. Read from photos

BODY_CLEAR = 2.1;               // bore 29.0; the 15X body (27.9 in the listing) fits too
POST_CLEAR = 0.3;

// ---- the clock, from its models ----
EDGE_X = 6;                     // side edge of the acrylic and board, from the standoff
FACE_FRONT = -27.6;
FACE_BACK  = -21.6;
BOARD_FRONT = -1.6;
BAFFLE_X = -6.4;                // outer edge of the light baffle and LED tiles

// ---- the holder ----
WALL   = 4;
H      = 18;                    // ring
BAND   = 9;                     // closed band below the two openings
LEVER  = 28;                    // leg below the standoff. The travel corners start at 29
REACH  = 26.55;                 // standoff to loupe centre
RING_Y = -8;                    // ring 1 behind the front of the face, 11 from the wall
EDGE_GAP = 0.2;                 // to the acrylic's edge
SIDE_GAP = 0.2;                 // tab to the acrylic, and tab to the board
NOSE = 5.2;                     // tab's round end, about the standoff
eps = 0.01;

BORE_R = (LOUPE_BODY_D + BODY_CLEAR) / 2;
RING_R = BORE_R + WALL;
TOP = H / 2;
OPEN_H = 11;                    // both openings, down from the ring's top
BAND_Z = TOP - OPEN_H - BAND;
REST_X = EDGE_X + EDGE_GAP;     // the flat side
RELIEF_X = EDGE_X + 1.2;        // behind the acrylic, clear of the board's edge
TAB_FRONT = FACE_BACK + SIDE_GAP;
TAB_BACK = BOARD_FRONT - SIDE_GAP;
assert(RING_R + RING_Y < 22 - 2, "ERROR: the ring comes within 2 mm of the wall");
assert(RING_Y - RING_R >= FACE_FRONT, "ERROR: the ring sticks out past the front of the face");
assert(LOUPE_BODY_D > 20 + 4, "ERROR: the loupe could slip out through an opening");
assert(REACH - BORE_R - RELIEF_X >= 3, "ERROR: under 3 mm between the bore and the clock's side");
assert(NOSE - (POST_D + POST_CLEAR) / 2 >= 1.7, "ERROR: under 1.7 mm of plastic around the standoff");
assert(-NOSE - BAFFLE_X >= 1, "ERROR: the tab comes within 1 mm of the light baffle");

// tangent point on the ring
a1 = atan2(FACE_FRONT + 1 - RING_Y, REST_X - REACH) + acos(RING_R / norm([REST_X - REACH, FACE_FRONT + 1 - RING_Y]));

module plan2d() {
    translate([REACH, RING_Y]) circle(RING_R, $fn = 240);
    polygon([[REST_X, FACE_FRONT + 1], [REACH + RING_R * cos(a1), RING_Y + RING_R * sin(a1)], [REACH, RING_Y],
             [REACH, TAB_BACK], [RELIEF_X, TAB_BACK], [RELIEF_X, FACE_BACK + 1], [REST_X, FACE_BACK + 1]]);
}
// circle through three points, for the curve under the ring
P0 = [REACH + RING_R, BAND_Z]; P1 = [REACH + 1, BAND_Z - 6]; P2 = [EDGE_X + 7, -LEVER];
d_ = 2 * (P0[0] * (P1[1] - P2[1]) + P1[0] * (P2[1] - P0[1]) + P2[0] * (P0[1] - P1[1]));
C = [((P0*P0) * (P1[1] - P2[1]) + (P1*P1) * (P2[1] - P0[1]) + (P2*P2) * (P0[1] - P1[1])) / d_,
     ((P0*P0) * (P2[0] - P1[0]) + (P1*P1) * (P0[0] - P2[0]) + (P2*P2) * (P1[0] - P0[0])) / d_];
CR = norm(P0 - C);
t0 = atan2(P0[1] - C[1], P0[0] - C[0]); t2 = atan2(P2[1] - C[1], P2[0] - C[0]);

module side(y0, y1) { translate([0, y1, 0]) rotate([90, 0, 0]) linear_extrude(y1 - y0) children(); }          // drawn in x, z
module across(x0, x1) { translate([x0, 0, 0]) rotate([90, 0, 90]) linear_extrude(x1 - x0) children(); }       // drawn in y, z
// opening in the ring: half-width w at the top, 45 degree sides, 6 wide at the bottom
module opening(w) { polygon([for (p = [[-w, 1], [-w, w - 3 - OPEN_H], [-3, -OPEN_H], [3, -OPEN_H], [w, w - 3 - OPEN_H], [w, 1]]) [REACH + p[0], TOP + p[1]]]); }

module holder() difference() {
    union() {
        difference() {
            translate([0, 0, -LEVER]) linear_extrude(TOP + LEVER) plan2d();
            side(-60, 60) polygon(concat([[70, BAND_Z]], [for (i = [0 : 64]) C + CR * [cos(t0 + (t2 - t0) * i / 64), sin(t0 + (t2 - t0) * i / 64)]],
                                         [[EDGE_X + 7, -LEVER - 5], [70, -LEVER - 5]]));
            across(-20, 80) polygon([[40, BAND_Z], [TAB_BACK, BAND_Z], [-13, -LEVER], [-13, -LEVER - 5], [40, -LEVER - 5]]);
        }
        side(TAB_FRONT, TAB_BACK) {                                                                           // tab in the gap
            circle(NOSE, $fn = 120);
            translate([-NOSE, 0]) square([NOSE + RELIEF_X + 2, TOP]);                                         // flat top, on the bed
            translate([0, -NOSE]) square([RELIEF_X + 2, NOSE + 1]);
        }
    }
    side(-60, 60) circle(d = POST_D + POST_CLEAR, $fn = 96);                                                  // the standoff
    translate([REACH, RING_Y, -60]) cylinder(r = BORE_R, h = 120, $fn = 240);
    translate([REACH, RING_Y, TOP - 1.2]) cylinder(r1 = BORE_R, r2 = BORE_R + 1.2 + eps, h = 1.2 + eps, $fn = 240);
    side(-60, RING_Y) opening(10);                                                                            // thumb, front
    side(RING_Y, 60) opening(13);                                                                             // finger, back
}
module clock_face()  { color([0.45, 0.72, 0.9]) side(FACE_FRONT, FACE_BACK) difference() { translate([-54, -55]) square([60, 95]); circle(d = 3.5, $fn = 48); } }
module clock_board() { color([0.9, 0.91, 0.92]) side(BOARD_FRONT, 0) difference() { translate([-54, -55]) square([60, 95]); circle(d = 3.2, $fn = 48); } }
module standoff()    { color([0.8, 0.65, 0.3]) side(FACE_BACK, BOARD_FRONT) difference() { circle(d = POST_D, $fn = 64); circle(d = 2.5, $fn = 32); } }
module loupe()       { color([0.12, 0.12, 0.13]) translate([REACH, RING_Y, TOP]) rotate_extrude($fn = 120)
        polygon([[9.5, -27.6], [13.45, -27.6], [13.45, -2], [18.05, 1.4], [18.05, 2.4], [16.5, 2.4], [10.5, -3.6], [9.5, -6]]); }

assert(part == "print" || part == "placed" || part == "contact" || part == "hole", str("ERROR: unknown part: ", part));
if (part == "print") translate([0, 0, TOP]) rotate([180, 0, 0]) translate([-REACH, -RING_Y, 0]) holder();
else if (part == "placed") holder();
else {
    color([0.95, 0.93, 0.85]) render() holder();
    standoff();
    clock_board();
    color([0.25, 0.26, 0.29]) translate([-54, -21.3, -55]) cube([54 + BAFFLE_X, 9.7, 95]);                    // baffle and LED tiles
    color([0.5, 0.62, 0.82]) side(0, 3) difference() { translate([-6, -55]) square([12, 61]); circle(d = 3.4, $fn = 48); }     // corner foot's rail
    color([0.6, 0.6, 0.62]) { side(3, 4.65) circle(d = 5.7, $fn = 48); side(-7, 3) circle(d = 3, $fn = 32); }                  // the back screw it already has
    if (part == "contact") {
        clock_face(); loupe();
        color([0.6, 0.6, 0.62]) { side(FACE_FRONT - 1.65, FACE_FRONT) circle(d = 5.7, $fn = 48); side(FACE_FRONT, FACE_FRONT + 10) circle(d = 3, $fn = 32); }
    }
}
