include <BOSL2/std.scad>
include <BOSL2/screws.scad>

perfboard_screw_dia = 2;
perfboard_screw_offset = 1.75-0.05;
perfboard_thickness = 1.5;
perfboard_margin=2;

perfboard_x=60;
perfboard_y=40;
wall_thickness=2;

modbus_width=12.1;
modbus_height=8.20;
mobus_bottom_overhang=3.00;

usb_width=12.20+2.00;
usb_heigth=8.00;
usb_offset=14.00; //from top of perfboard to center of usb connector

disp_board_width=38.20+0.15+0.07+0.05+0.05+0.05+0.2;
disp_board_height=12.10+0.07-0.07;
disp_glass_width=30+0.15+0.07+0.05+0.05+0.05+0.2+0.2+0.2;
disp_glass_height=11.65+0.07+0.4;
disp_glass_offset_left=5.50-0.1-0.1;
disp_glass_thick=1.0+0.25;
disp_cables_width=2.00;
disp_cables_thick=0.5+0.25;
disp_bearing_wall_thick=2.5+0.5+0.25;

disp_h_offset=5;
//disp_w_offset=8;
disp_margins=2; // how much of extra space with disp_bearing_wall_thick 

bottom_dist=5;
top_dist=20;

$fn=360;
rnd = wall_thickness/2;
total_width=perfboard_x+perfboard_margin+2*wall_thickness;
total_depth=perfboard_y+perfboard_margin+2*wall_thickness;
wall_longer=total_width-2*wall_thickness;
usb_mask_height=usb_offset-usb_heigth/2;

module surface_perfboard_screw(screw="M2,10"){
    color("red")
    translate([0,0,wall_thickness+rnd/3])
    screw_hole(screw,head="flat",counterbore=0,anchor=TOP);
}

module tb_surface(){
    difference(){
        cuboid([total_width, total_depth, wall_thickness], anchor=[-1,-1,-1], rounding=rnd, edges=[TOP, "Z"]); // main front/back

        translate([(total_width-perfboard_x)/2+perfboard_screw_offset,(total_depth-perfboard_y)/2+perfboard_screw_offset,0]) surface_perfboard_screw();
        translate([(total_width+perfboard_x)/2-perfboard_screw_offset,(total_depth-perfboard_y)/2+perfboard_screw_offset,0]) surface_perfboard_screw();

        translate([(total_width-perfboard_x)/2+perfboard_screw_offset,(total_depth+perfboard_y)/2-perfboard_screw_offset,0]) surface_perfboard_screw();
        translate([(total_width+perfboard_x)/2-perfboard_screw_offset,(total_depth+perfboard_y)/2-perfboard_screw_offset,0]) surface_perfboard_screw();
    }
}

module display(thickness=wall_thickness){
  rotate([90,0,0]){
    color("darkgrey")
    cube([disp_board_width, disp_board_height, thickness]);

    color("cyan")
    translate([disp_glass_offset_left,(disp_board_height-disp_glass_height)/2,thickness])
      cube([disp_glass_width, disp_glass_height, disp_glass_thick]);

    color("gold")
    translate([0,0,thickness])
      cube([disp_cables_width, disp_board_height, disp_cables_thick]);
  }
}
