include <common.scad>;

disp_w_offset=(wall_longer-disp_board_width-disp_glass_offset_left)/2;
top_wall_side=top_dist+perfboard_thickness;

module top(){
  tb_surface();
  
  // usb-side
  translate([total_width-wall_thickness,0,-top_wall_side]) {
    difference(){
      color("teal")
        cuboid([wall_thickness,total_depth, top_wall_side], anchor=[-1,-1,-1], rounding=rnd, edges=[FRONT+RIGHT, BACK+RIGHT]);
      
      color("blue")
        translate([0,total_depth/2,0])
          cuboid([wall_thickness,usb_width, usb_mask_height+usb_heigth], anchor=[-1,0,-1]);
    }
  }

  // modbus side
  translate([0,0,-top_wall_side]) {
    difference(){
      
      color("green")
        cuboid([wall_thickness,total_depth, top_wall_side], anchor=[-1,-1,-1], rounding=rnd, edges=[FRONT+LEFT, BACK+LEFT]);
      
      color("darkgreen")
        translate([0,total_depth/2,0])
          cuboid([wall_thickness,modbus_width, modbus_height], anchor=[-1,0,-1]);
    }
  }
  
  // back side
  translate([wall_thickness,total_depth-wall_thickness,-top_wall_side]) {
    difference(){
      union(){
        color("orange")
          cube([wall_longer, wall_thickness, top_wall_side]);
        
        color("brown")
          translate([disp_w_offset-disp_margins,wall_thickness-disp_bearing_wall_thick,disp_h_offset-disp_margins]) 
            cube([disp_margins+disp_board_width+disp_margins,disp_bearing_wall_thick,disp_margins+disp_board_height+disp_margins]);
      }
      
      mirror([0,1,0]) translate([disp_w_offset,+disp_glass_thick,disp_h_offset]) display();
    }
  }
  
  // display side
  color("pink")
  translate([wall_thickness,0,-top_wall_side]) {
    difference(){
      cube([wall_longer, wall_thickness, top_wall_side]);
    }
  }
}

top();

/*
test_board_w=45;
test_board_h=18;
difference(){
  cube([test_board_w,disp_bearing_wall_thick,test_board_h]);
  translate([(test_board_w-disp_board_width)/2,wall_thickness+disp_glass_thick,(test_board_h-disp_board_height)/2])
    display();
}*/
