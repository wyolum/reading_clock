// ============================================================================
// 2026-12-18 Travel corner protectors for the reading clock: four caps that
// slip over the clock's corners for the trip to Chicago (reading on Jan 1).
//
// Each cap is two edge walls, a lip over the front of the face, and a plate
// behind the clock's back parts. The lip bears on the acrylic face; the plate
// sits 22 off the carrier's back, where the corner foot, the jack bracket and
// the standoff hangers end, so nothing on the back carries the load alone.
//
// Clock numbers used (all from the existing models, none measured for this):
//   outline 416 x 208, corner radius 4     2026-12-04_clock_stack.scad (BOARD 208, two boards, CORNER_R 4)
//   carrier back to face front 27.6        same file (BACK_T 1.6 + GAP 20 + FACE_T 6)
//   back parts stand 22 off the board      2026-12-07_corner_foot.scad F_TAB_H, spine FOOT_H, hanger SUPPLY_BACK
//   corner screw 6 from both edges         BOARD / 2 - ROD_C = 104 - 98
//   power jack flange d 15 x 3 outside the side edge, centre 24 up from the bottom
//   edge and 12 behind the board           2026-12-05_hanger_vs_bracket_view.scad, corner foot F_TAB_Y -80, F_JACK_Z 12
//
// Axes for one cap: origin at the clock's corner, u along the long edge and v
// along the short edge, both pointing into the clock; z as in the clock stack
// (0 = carrier back face, + toward the viewer of the clock).
//
// Two shapes, two of each: A fits bottom-left and top-right (seen from the
// front), B is its mirror for bottom-right and top-left. Both have the jack
// slot, so it does not matter which bottom corner has the jack.
// Fitting: push the cap onto the long edge first (move it along v); the jack
// flange runs up the slot.
//
// Print: long-edge wall flat on the bed, as exported. No supports: every other
// surface is vertical. All four fit one 270 bed.
//
// Export: openscad -D 'part="A"' -o ../stl/travel_corner_A_qty=2.stl 2026-12-18_travel_cradle.scad
//         openscad -D 'part="B"' -o ../stl/travel_corner_B_qty=2.stl 2026-12-18_travel_cradle.scad
// Pictures: -D 'part="plate"' (all four as printed), -D 'part="assembly"' (on a sketch of the clock)
// ============================================================================
part = "A";                     // A | B | plate | assembly

// the clock
CLOCK_W  = 416;
CLOCK_H  = 208;
CORNER_R = 4;
Z_FRONT  = 27.6;                // face front
Z_BACK   = -22;                 // ends of the corner foot, jack bracket, hangers, spine feet
SCREW_IN = 6;                   // corner screw, from both edges
JACK_V   = 24;                  // jack centre, up from the bottom edge
JACK_Z   = -12;                 // jack centre, behind the board
JACK_FLANGE_D = 15;

// the cap
CLEAR   = 0.5;                  // gap to the clock, each side and front and back
WALL_T  = 4.0;                  // edge walls
ARM     = 75;                   // reach along each edge: covers the hanger on a top corner tile
LIP_W   = 12;                   // lip over the face, in from the edge
LIP_T   = 4.0;                  // thicker than a screw head, so the head sits below the lip's front
PLATE_T = 3.0;                  // plate behind the back parts
HEAD_HOLE_D = 9.0;              // hole in the lip around the corner screw head. Head size NOT MEASURED (M3 pan head is 5.6)
SLOT_MARGIN = 1.5;              // around the jack flange
CHAMFER = 3.0;                  // outside corner, 45 degrees so it prints off the bed
eps = 0.01;

z0 = Z_BACK - CLEAR - PLATE_T;  // back of the plate
z1 = Z_BACK - CLEAR;            // plate's inner face
z2 = Z_FRONT + CLEAR;           // lip's inner face
z3 = z2 + LIP_T;                // front of the lip
out = CLEAR + WALL_T;           // outside faces at u, v = -out

assert(-JACK_Z + JACK_FLANGE_D / 2 + SLOT_MARGIN < -z1 + eps, "ERROR: the jack slot runs past the plate");

module outer2d() {
    polygon([[-out + CHAMFER, -out], [ARM, -out], [ARM, ARM], [-out, ARM], [-out, -out + CHAMFER]]);
}
module cavity2d() {             // the clock's corner, grown by CLEAR
    offset(CORNER_R + CLEAR, $fn = 48) translate([CORNER_R, CORNER_R]) square(ARM + 10);
}

module cap() {
    difference() {
        translate([0, 0, z0]) linear_extrude(z3 - z0) outer2d();
        // the clock
        translate([0, 0, z1]) linear_extrude(z2 - z1) cavity2d();
        // open front: only an L-shaped lip is left over the face
        translate([LIP_W, LIP_W, z2 - eps]) cube([ARM, ARM, LIP_T + 2 * eps]);
        // corner screw head
        translate([SCREW_IN, SCREW_IN, z2 - eps]) cylinder(d = HEAD_HOLE_D, h = LIP_T + 2 * eps, $fn = 48);
        // jack flange: a slot up the short-edge wall, open at the wall's end and at the plate
        translate([-out - eps, JACK_V - JACK_FLANGE_D / 2 - SLOT_MARGIN, z1 - eps])
            cube([WALL_T + 2 * eps, ARM, JACK_Z + JACK_FLANGE_D / 2 + SLOT_MARGIN - z1 + eps]);
    }
}

module cap_A() { cap(); }
module cap_B() { mirror([1, 0, 0]) cap(); }

// as printed: the long-edge wall (v = -out) on the bed
module printed(shape) {
    translate([0, 0, out]) rotate([90, 0, 0]) if (shape == "A") cap_A(); else cap_B();
}

// a sketch of the clock for the picture: boards, light block, face, and the back parts as plain blocks
module clock_sketch() {
    module outline() { offset(CORNER_R, $fn = 32) square([CLOCK_W - 2 * CORNER_R, CLOCK_H - 2 * CORNER_R], center = true); }
    color([0.93, 0.93, 0.9]) linear_extrude(1.6) outline();
    color([0.3, 0.3, 0.3]) translate([0, 0, 11.6]) linear_extrude(9.7) square([2 * 183.2 + 24.8, 183.2], center = true);
    color([0.7, 0.85, 0.95, 0.35]) translate([0, 0, 21.6]) linear_extrude(6) outline();
    color([0.25, 0.45, 0.8]) {
        for (s = [-1, 1]) translate([s * (CLOCK_W / 2 - 7.5), -80, -11]) cube([15, 28, 22], center = true);   // corner foot and jack bracket tabs
        for (s = [-1, 1]) translate([s * (CLOCK_W / 2 - 43), 61, -11]) cube([53, 23, 22], center = true);     // standoff hangers, position approximate
        translate([0, 0, -4]) cube([26, 206, 8], center = true);                                               // spine
    }
    color([0.15, 0.15, 0.15]) translate([-CLOCK_W / 2 - 3, -CLOCK_H / 2 + JACK_V, JACK_Z]) rotate([0, 90, 0])
        cylinder(d = JACK_FLANGE_D, h = 3, $fn = 32);                                                          // jack flange, drawn on the left
}

module on_clock() {
    cx = CLOCK_W / 2; cy = CLOCK_H / 2;
    translate([-cx, -cy, 0]) cap_A();                                   // bottom-left
    translate([cx, cy, 0]) rotate(180) cap_A();                         // top-right
    translate([cx, -cy, 0]) cap_B();                                    // bottom-right
    translate([-cx, cy, 0]) rotate(180) cap_B();                        // top-left
}

if (part == "A") printed("A");
else if (part == "B") printed("B");
else if (part == "plate") {
    for (i = [0, 1]) {
        translate([i * 95 - 90, 0, 0]) printed("A");
        translate([i * 95 + 5 + ARM, 75, 0]) printed("B");
    }
}
else if (part == "assembly") { clock_sketch(); color([0.95, 0.55, 0.1]) on_clock(); }
else assert(false, str("unknown part: ", part));

echo(str("cap: ", ARM + out, " x ", ARM + out, " along the edges, ", z3 - z0, " front to back; inside depth ", z2 - z1,
         " for a clock ", Z_FRONT - Z_BACK, " deep"));
