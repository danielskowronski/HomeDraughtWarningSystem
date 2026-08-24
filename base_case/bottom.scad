include <common.scad>;

bottom_wall_side=bottom_dist+perfboard_thickness;

module bottom(){
  tb_surface();
  
  // usb-side
  translate([total_width-wall_thickness,0,-bottom_wall_side]) {
    color("teal")
      cuboid([wall_thickness,total_depth, bottom_wall_side], anchor=[-1,-1,-1], rounding=rnd, edges=[FRONT+RIGHT, BACK+RIGHT]);
    
    color("blue")
      translate([0,total_depth/2,-bottom_dist])
        cuboid([wall_thickness,usb_width, usb_mask_height], anchor=[-1,0,0]);
  }

  
  // modbus side
  translate([0,0,-bottom_wall_side]) {
    difference(){
      color("green")
        cuboid([wall_thickness,total_depth, bottom_wall_side], anchor=[-1,-1,-1], rounding=rnd, edges=[FRONT+LEFT, BACK+LEFT]);
      color("lightgreen")
        translate([0,total_depth/2,0])
          cuboid([wall_thickness, modbus_width, mobus_bottom_overhang], anchor=[-1,0,-1]);
        
    }
  }
  
  // back side
  color("pink")
  translate([wall_thickness,total_depth-wall_thickness,-bottom_wall_side]) {
    difference(){
      cube([wall_longer, wall_thickness, bottom_wall_side]);
    }
  }
  
  // display side
  color("orange")
  translate([wall_thickness,0,-bottom_wall_side]) {
    difference(){
      cube([wall_longer, wall_thickness, bottom_wall_side]);
    }
  }

}

bottom();
