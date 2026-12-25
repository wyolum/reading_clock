// ============================================================================
// 2026-12-25 Middle brace (spine) with the card holder built in, version 3, for
// the reading clock. Replaces 2026-12-05_spine.scad. Justin, 2026-12-25: "how
// about we build it into the middle brace. while we are at it, we can make more
// clearance for the clock and data jumper there", then "I'm not using the two
// screws in the middle of that helps. and the cards slide out the top?", then "remove the ramp. the open front [eliminates]
// the need and printing is easier": the thumb notch at the cards' bottom edge is gone.
//
// The cards stand on end, 86 mm along the brace, in a frame with a window in both faces.
// They drop in from the top, over the top foot, and rest on the frame's floor.
// Out: slide them up with a thumb on the open front and pull them out the top.
// The clock has to be off the wall for that.
// Nothing but gravity holds them down: tape over the top for a trip.
//
// Screws: the four at the ends only, (+/-6, +/-98), M3 x 8, 2.5 of plastic under
// the head as before. The top two are reached through the card channel, also with the
// cards in. A foot without screws rests on the boards in the middle.
//
// Wires: the brace is a bridge, UNDER_Z = 10 off the boards between the feet.
// The 2026-12-05 spine lay on the boards with tunnels 9 wide and 3 high.
//
// View and axes: as in 2026-12-05_spine.scad. The BACK of the clock as you
// look at it, x across (seam at x = 0), y up, z = 0 on the boards' back face,
// +z toward you and the wall.
//
// Where the wires are, read from his photo with a camera pose fitted to 21
// tile holes (mean error 3.5 pixels, about 0.5 mm at the near edge):
//   jumper  from tile T8's output header on the right board, (27.8, 61), to
//           T0's input header on the left board, (-27.8, -61). The plugs lie
//           at 45 degrees and point at the brace.
//   supply  crosses at y = -20 to -24.
//
// Print: as exported, wall side on the bed. The one wide ceiling is under the top foot, over
// the card channel, 4 mm above the bed: a small comb is printed there with the part to
// hold it up (COMB = true). It is not attached: push it out. No other supports.
//
// Export: openscad -o ../stl/spine_card_holder.stl 2026-12-25_spine_card_holder_v3.scad
// Picture: openscad -o out.png -D 'part="assembly"' 2026-12-25_spine_card_holder_v3.scad  (needs ../stl)
// ============================================================================
part = "brace";                 // brace (as printed) | placed (on the clock's axes) | assembly
COMB = true;                    // the loose support comb under the top foot; false: use the slicer's supports there

// ---- the cards ----
CARD_W  = 86.0;                 // measured by Justin 2026-12-11; along the brace
CARD_H  = 54.0;                 // measured by Justin 2026-12-11; across it
CARD_T  = 0.20;                 // measured by Justin 2026-12-25: 1 mm for 5 cards
N_CARDS = 5;
SLACK   = 0.8;                  // spare depth: room for a sixth card, and for some sag in the channel's ceiling
SIDE_CLEAR = 0.3;               // each side
POCKET_T = N_CARDS * CARD_T + SLACK;      // 1.8

// ---- the clock, as in the 2026-12-05 spine ----
SEAM_X  = 6;                    // seam to the screw columns
SCREW_Y = [-98, 98];
LEN     = 206;
WALL_Z  = 22;                   // wall face

// ---- the brace ----
UNDER_Z = 10;                   // free height over the boards between the feet. Was 3 in the tunnels
HALF_W  = 13;                   // half width of the beam and the feet, as before
FOOT_L  = 14;                   // top and bottom feet, along the brace
MID_FOOT_Y0 = -12;              // middle foot, no screws: clear of the supply pair at -20
SKIN_T  = 3.0;                  // beam: plate on the wall side
EDGE_W  = 4.0;                  // beam: a rib along each edge
SCREW_D = 3.6;
HEAD_D  = 6.5;                  // wells for the screw heads, as before
FLOOR_T = 2.5;                  // plastic under the screw heads, as before
SEAT_STEP = 0.25;               // two bridge steps at the seats: one layer each

// ---- the frame ----
PY0     = 2;                    // the cards' floor: puts their top edge 1 below the top foot
LIP_T   = 2.4;                  // thickness of the lips on the wall side
LIP     = 1.6;                  // lips over the cards' long edges
LIP_B   = 1.5;                  // lip over the bottom edge
LEDGE   = 1.6;                  // ledge behind the cards, sides and bottom, 45 degrees
SIDE_W  = 6.0;                  // side rails
END_W   = 6.0;                  // frame below the pocket
COMB_T  = 0.8;                  // comb teeth
COMB_GAP = 0.2;                 // between the teeth and the ceiling: one layer
CORNER  = 2;
eps = 0.01;

// ---- worked out ----
FOOT_Y = LEN / 2 - FOOT_L;                                // 89: top foot's inner edge
PX  = CARD_H / 2 + SIDE_CLEAR;                            // half width of the channel
FX  = PX + SIDE_W;
FY0 = PY0 - END_W;
Z_FRONT = WALL_Z - LIP_T;                                 // channel: wall side
Z_BACK  = Z_FRONT - POCKET_T;                             // channel: board side

assert(part == "brace" || part == "placed" || part == "assembly", str("ERROR: unknown part: ", part));
assert(PY0 + CARD_W <= FOOT_Y, "ERROR: the top foot is behind the cards");
assert(LIP > 2 * SIDE_CLEAR + 0.5, "ERROR: a card pushed to one side is held by less than 0.5 at the other");
assert(Z_BACK - UNDER_Z >= 6, "ERROR: less than 6 left across the top foot, behind the cards");

module rect(x0, y0, x1, y1) { translate([x0, y0]) square([x1 - x0, y1 - y0]); }
module soft(r = CORNER) { offset(-r, $fn = 32) offset(r, $fn = 32) offset(r, $fn = 32) offset(-r) children(); }
module between(z0, z1) { translate([0, 0, z0]) linear_extrude(z1 - z0) children(); }

module outline2d() {            // the whole brace seen from the back
    soft() { rect(-HALF_W, -LEN / 2, HALF_W, LEN / 2); rect(-FX, FY0, FX, LEN / 2); }
}
module feet2d() {               // where it stands on the boards
    soft() rect(-HALF_W, -LEN / 2, HALF_W, -LEN / 2 + FOOT_L);
    soft(1) rect(-HALF_W, MID_FOOT_Y0, HALF_W, PY0);
    soft() rect(-HALF_W, FOOT_Y, HALF_W, LEN / 2);
}

module brace() {
    difference() {
        union() {
            between(UNDER_Z, WALL_Z) outline2d();
            between(0, UNDER_Z + 1) feet2d();
        }
        // lower beam: hollow on the board side, between the ribs
        between(UNDER_Z - eps, WALL_Z - SKIN_T)
            rect(-HALF_W + EDGE_W, -LEN / 2 + FOOT_L, HALF_W - EDGE_W, MID_FOOT_Y0);
        // the card channel, out through the top
        between(Z_BACK, Z_FRONT) rect(-PX, PY0, PX, LEN / 2 + eps);
        // open to the wall side between the lips, out through the top
        between(Z_BACK, WALL_Z + eps) rect(-PX + LIP, PY0 + LIP_B, PX - LIP, LEN / 2 + eps);
        // open to the board side up to the top foot, past a 45 degree ledge
        hull() {
            between(Z_BACK - eps, Z_BACK) rect(-PX, PY0, PX, FOOT_Y);
            between(Z_BACK - LEDGE, Z_BACK - LEDGE + eps) rect(-PX + LEDGE, PY0 + LEDGE, PX - LEDGE, FOOT_Y);
        }
        between(-eps, Z_BACK) rect(-PX + LEDGE, PY0 + LEDGE, PX - LEDGE, FOOT_Y);
        // screws
        for (s = [-1, 1], y = SCREW_Y) translate([s * SEAM_X, y, 0]) {
            translate([0, 0, -eps]) cylinder(d = SCREW_D, h = WALL_Z, $fn = 48);
            translate([0, 0, FLOOR_T]) cylinder(d = HEAD_D, h = WALL_Z, $fn = 64);
            translate([0, 0, FLOOR_T - SEAT_STEP]) intersection() {
                cylinder(d = HEAD_D, h = SEAT_STEP + eps, $fn = 64);
                translate([-HEAD_D / 2, -SCREW_D / 2, 0]) cube([HEAD_D, SCREW_D, SEAT_STEP + eps]);
            }
            translate([-SCREW_D / 2, -SCREW_D / 2, FLOOR_T - 2 * SEAT_STEP]) cube([SCREW_D, SCREW_D, SEAT_STEP + eps]);
        }
    }
}

// Loose comb: teeth along the brace on a thin base that stands on the bed. Beside the screw wells, not under them.
module comb() {
    y0 = FOOT_Y + 0.5; y1 = LEN / 2;
    w = PX - LIP - 1;
    between(WALL_Z - 0.6, WALL_Z) rect(-w, y0, w, y1);
    for (x = [-w + COMB_T / 2, -18.5, -12, 0, 12, 18.5, w - COMB_T / 2])
        between(Z_BACK + COMB_GAP, WALL_Z) rect(x - COMB_T / 2, y0, x + COMB_T / 2, y1);
}

module stack(up = 0) {          // the cards at rest, or slid up
    translate([-CARD_H / 2, PY0 + up, Z_FRONT - N_CARDS * CARD_T]) cube([CARD_H, CARD_W, N_CARDS * CARD_T]);
}

// ---- the clock around it, for the picture only ----
module wire(pts, d = 1.6) { for (i = [0 : len(pts) - 2]) hull() for (p = [pts[i], pts[i + 1]]) translate(p) sphere(d = d, $fn = 12); }
module clock_back() {
    BOARD = 208; TILE = 60.96; HO = 22.86; HI = 7.62;
    for (cx = [-BOARD / 2, BOARD / 2]) {
        color([0.88, 0.89, 0.9]) translate([cx, 0, -1.6]) linear_extrude(1.6) difference() {
            offset(4) square(BOARD - 8, center = true);
            for (dx = [-1, 0, 1], dy = [-1, 0, 1]) if (dx != 0 || dy != 0) translate([dx * 98, dy * 98]) circle(d = 3.2, $fn = 20);
        }
        color([0.5, 0.5, 0.52]) for (c = [-1, 0, 1], r = [-1, 0, 1], sx = [-1, 1], sy = [-1, 1], o = [HO, HI])
            translate([cx + c * TILE + sx * o, r * TILE + sy * o, 0]) cylinder(d = 5.5, h = 3, $fn = 24);
        color([0.2, 0.2, 0.2]) translate([cx - 19.3, -42.2, 0]) cube([38.6, 23.5, 12]);          // supply parts
        color([0.1, 0.1, 0.1]) for (y = [-29.2, -47]) translate([cx + 39.5, y - 1.3, 0]) cube([51, 2.6, 8.5]);   // Pico sockets
    }
    color([0.1, 0.5, 0.3]) translate([BOARD / 2 + 39.5, -48.6, 8.5]) cube([51, 21, 2]);          // Pico
    color([0.85, 0.45, 0.1]) for (s = [-1, 1]) translate([s * (BOARD / 2 + TILE), TILE + HI, 0]) import("../stl/wyobean_hanger_standoff.stl");
    // jumper plugs and wire, and the supply pair, placed from his photo; heights and the hidden part are a sketch
    color([0.1, 0.1, 0.1]) {
        translate([29.1, 59.7, 0]) rotate([0, 0, 135]) translate([-2, -2.6, 0]) cube([18, 5.2, 5]);
        translate([-29.1, -62.2, 0]) rotate([0, 0, 45]) translate([-2, -2.6, 0]) cube([18, 5.2, 5]);
    }
    color([0.3, 0.35, 0.85]) wire([[17, 71, 3], [8, 74, 3], [-6, 68, 2], [-28, 55, 2], [-42, 38, 2], [-46, 19, 2], [-42, -5, 4], [-32, -28, 10], [-24, -45, 11], [-14, -51, 6], [-17, -50, 3]]);
    color([0.8, 0.1, 0.1]) wire([[48, -20, 2], [15, -19, 2], [-14, -23, 2], [-60, -28, 10], [-88, -33, 8]]);
    color([0.1, 0.1, 0.1]) wire([[48, -22, 2], [15, -21, 2], [-14, -25, 2], [-60, -30, 10], [-88, -36, 8]]);
}

if (part == "brace") translate([0, 0, WALL_Z]) rotate([180, 0, 0]) { brace(); if (COMB) comb(); }
else if (part == "placed") brace();
else { clock_back(); color([0.95, 0.93, 0.85]) render() brace(); color([0.08, 0.08, 0.1]) stack(); }

echo(str("brace ", 2 * FX, " x ", LEN, " x ", WALL_Z, "; channel ", 2 * PX, " x ", POCKET_T, ", z ", Z_BACK, " to ", Z_FRONT,
         "; cards at y ", PY0, " to ", PY0 + CARD_W, "; free height ", UNDER_Z));
