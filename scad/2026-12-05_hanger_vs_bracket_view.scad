// 2026-12-05 Picture only: the hanger on its riser beside the light box jack bracket, both on the
// carrier's back face (z = 0), with the wall drawn as a thin sheet at z = 22. Not a part to print.
WALL = 22;
color([0.93, 0.93, 0.9]) translate([20, -110, -1.6]) cube([90, 80, 1.6]);            // corner of the carrier
color([0.25, 0.45, 0.8]) import("../../LightBoxUltim8x8/stl/jack_bracket.stl", convexity = 6);
color([0.15, 0.15, 0.15]) translate([104, -80, 12]) rotate([0, -90, 0]) {            // jack, sizes as in the bracket file
    translate([0, 0, -3]) cylinder(d = 15, h = 3, $fn = 48);
    cylinder(d = 11.4, h = 9, $fn = 48);
    translate([0, 0, 9]) cylinder(d = 12.5, h = 14, $fn = 48);
}
color([0.95, 0.8, 0.15]) translate([55, -75, 0]) import("../stl/wyobean_hanger_standoff.stl", convexity = 6);
color([0.5, 0.5, 0.5, 0.35]) translate([20, -110, WALL]) cube([90, 80, 0.4]);        // the wall
