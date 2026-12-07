// ============================================================================
// 2026-12-07 Corner foot for the reading clock: the jack bracket's shape
// without the jack hole, mirrored, for the bottom outer corner that has no
// jack bracket. The two bottom corners then look the same from the back and
// both rest on the wall at 22 off the board, like the standoff hangers and
// the spine's feet.
//
// All sizes are the jack bracket's (LightBoxUltim8x8/scad/2026-12-03_jack_bracket.scad):
// a 3 mm rail on the board's bare margin under the corner screw and the
// mid-side screw (both 3 mm longer than bare), and a 28 x 22 tab with two
// gussets, flush with the board edge.
//
// Axes: the BACK of the clock as in 2026-12-05_spine.scad, origin at the
// board's center, z = 0 on the board's back face. Seen from the back the jack
// bracket is on the right, by the Pico (Justin, 2026-12-07): that is the
// mirror of the shape as modeled. The foot is the shape as modeled, on the
// left board's left (-x) edge.
//
// Print as modeled, rail flat on the bed.
// Export: openscad -o ../stl/corner_foot.stl 2026-12-07_corner_foot.scad
// ============================================================================
F_OUTER    = 208;
F_CORNER_R = 4;
F_ROD_C    = 98;
F_RAIL_T   = 3.0;
F_RAIL_X1  = -92.0;
F_RAIL_Y1  = 6.0;
F_SCREW_D  = 3.4;
F_TAB_Y    = -80;                 // tab center, where the jack bracket has the jack
F_TAB_T    = 2.4;
F_TAB_W    = 28;
F_TAB_H    = 22;
F_PAD_X1   = -89.0;
F_JACK_Z   = 12;
F_JACK_D   = 12.0;
f_eps = 0.01;
f_edge = -F_OUTER / 2;

module foot_board2d() { offset(F_CORNER_R, $fn = 48) square(F_OUTER - 2 * F_CORNER_R, center = true); }

module foot_rail2d() {
    difference() {
        intersection() {
            foot_board2d();
            union() {
                translate([f_edge, f_edge]) square([F_RAIL_X1 - f_edge, F_RAIL_Y1 - f_edge]);
                translate([f_edge, F_TAB_Y - F_TAB_W / 2]) square([F_PAD_X1 - f_edge, F_TAB_W]);
            }
        }
        for (y = [-F_ROD_C, 0]) translate([-F_ROD_C, y]) circle(d = F_SCREW_D, $fn = 48);
    }
}

// as modeled: on the -x edge. jack_hole = true, mirrored, draws the jack bracket itself (pictures only).
module foot_shape(jack_hole = false) {
    linear_extrude(F_RAIL_T) foot_rail2d();
    difference() {
        union() {
            translate([f_edge, F_TAB_Y - F_TAB_W / 2, 0]) cube([F_TAB_T, F_TAB_W, F_TAB_H]);
            for (y = [F_TAB_Y - F_TAB_W / 2, F_TAB_Y + F_TAB_W / 2 - F_TAB_T])
                translate([0, y + F_TAB_T, 0]) rotate([90, 0, 0]) linear_extrude(F_TAB_T)
                    polygon([[f_edge, 0], [F_PAD_X1, 0], [F_PAD_X1, F_RAIL_T], [f_edge + F_TAB_T, F_TAB_H], [f_edge, F_TAB_H]]);
        }
        if (jack_hole) translate([f_edge - f_eps, F_TAB_Y, F_JACK_Z]) rotate([0, 90, 0])
            cylinder(d = F_JACK_D, h = F_TAB_T + 2 * f_eps, $fn = 64);
    }
}

module corner_foot() { foot_shape(false); }

corner_foot();
echo(str("corner foot: rail ", F_RAIL_X1 - f_edge, " x ", F_RAIL_Y1 - f_edge, " x ", F_RAIL_T, "; tab ", F_TAB_W, " x ", F_TAB_H));
