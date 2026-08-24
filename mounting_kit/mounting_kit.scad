include <BOSL2/std.scad>
include <BOSL2/screws.scad>

plate_outer_dia = 80;
plate_inner_dia = 40;
screws_dist_edge = 48;

nut_thickness = 3.2;
screw_overead = 2.0;
nut_size = "M4";
screw_dria = 4.2;

$fn = 360;
plate_thickness = nut_thickness + screw_overead;
screw_from_center = screws_dist_edge / 2;

module screw_hole() {
  color("red") {
    nut_trap_inline(nut_thickness, nut_size);
    cylinder(d=screw_dria, h=plate_thickness);
  }
}

difference() {
  cylinder(plate_thickness, d=plate_outer_dia);
  cylinder(plate_thickness, d=plate_inner_dia);
  translate([+screw_from_center, +screw_from_center, 0]) screw_hole();
  translate([+screw_from_center, -screw_from_center, 0]) screw_hole();
  translate([-screw_from_center, +screw_from_center, 0]) screw_hole();
  translate([-screw_from_center, -screw_from_center, 0]) screw_hole();
}
