// ============================================================================
// 2026-12-05 WyoBean wall hanger with a taller center block, for the reading clock.
//
// The plain hanger (../stl/wyobean_hanger.stl, 8 mm tall) puts the wall 8 mm
// behind the carrier board. The jack bracket that holds the power jack
// (LightBoxUltim8x8/scad/2026-12-03_jack_bracket.scad) stands TAB_H = 22 mm
// off the same board face. This part brings the hanger's wall face flush with
// the top of the bracket tab:
//
//   STANDOFF = SUPPLY_BACK - HANGER_H = 22 - 8 = 14 mm
//
// Justin, 2026-12-06: the flange keeps its original 1 mm thickness and only
// the center block goes out to the new height. (The first version lifted the
// whole hanger on a riser and counterbored the holes; dropped.) So the screws
// and the screw pattern are exactly as on the plain hanger.
//
// How: the plain hanger has levels z = 0, 1, 4.5, 8: flange 0 to 1, block 1 to
// 8 with the keyhole lip at 4.5. The part of the block under the lip is made
// STANDOFF taller, so the keyhole and its lip are unchanged and the pocket
// behind the lip is STANDOFF deeper.
//
// Board face at z = 0, wall face at z = SUPPLY_BACK. Print as modeled.
// Export: openscad -o ../stl/wyobean_hanger_standoff.stl 2026-12-05_hanger_standoff.scad
// ============================================================================
SUPPLY_BACK = 22;               // jack bracket TAB_H: JACK_Z 12 + JACK_HOLE_D / 2 6 + 4
HANGER_H    = 8;                // height of wyobean_hanger.stl
FLANGE_T    = 1;                // its flange
STANDOFF    = SUPPLY_BACK - HANGER_H;
show_plain  = false;            // true: the plain hanger beside it, for a picture
BIG = 200;
eps = 0.01;

assert(STANDOFF >= 0, "ERROR: the hanger is already taller than the supply");

module hanger() { import("../stl/wyobean_hanger.stl", convexity = 6); }

// The plain hanger is three prisms (every wall is vertical), so rebuild it from its three sections.
module section(z) { projection(cut = true) translate([0, 0, -z]) hanger(); }
LIP_Z = 4.5;                    // keyhole lip level in the plain hanger
linear_extrude(FLANGE_T, convexity = 6) section(FLANGE_T / 2);                        // flange, as it was
translate([0, 0, FLANGE_T]) linear_extrude(LIP_Z - FLANGE_T + STANDOFF, convexity = 6)  // block under the lip, lengthened
    section((FLANGE_T + LIP_Z) / 2);
translate([0, 0, LIP_Z + STANDOFF]) linear_extrude(HANGER_H - LIP_Z, convexity = 6)   // block from the lip up
    section((LIP_Z + HANGER_H) / 2);
if (show_plain) color([0.6, 0.6, 0.6]) translate([70, 0, 0]) hanger();

echo(str("block lengthened ", STANDOFF, " mm; wall face ", SUPPLY_BACK, " mm off the board; flange ", FLANGE_T, " mm"));
