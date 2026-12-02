// KIN S1 case — parametric source (OpenSCAD 2021.01 or newer)
//
// Render one part from the command line, for example:
//   openscad -D 'part="front"' -o stl/kin_s1_front.stl kin_case.scad
// Parts: front, lid, buttons, coupon, assembly (preview only), exploded (preview only)
//
// Measure your own modules before printing and edit the numbers below.
// docs/06-casing.md explains every value. All sizes in millimetres.
//
// Coordinates: Y up, Z from the front face (z = 0) toward the back. Seen from the BACK
// (how you look into the shell while assembling) X points right. Seen from the front,
// the lanyard hole is top-left and the USB-C port and switch are on the right side.

part = "assembly";

/* [Body] */
body_w = 46;          // outer width
body_h = 72;          // outer height
body_d = 19;          // outer depth (front face to back face)
corner_r = 9;         // corner radius seen from the front
edge_r = 2;           // rounding of front and back edges
wall = 1.8;           // side wall thickness
plate = 1.6;          // front plate thickness
lid_t = 1.6;          // back lid thickness

/* [E-paper module, 1.54 in 200x200 SSD1681] */
epd_board_w = 33.0;
epd_board_h = 48.0;
epd_board_t = 1.2;
epd_board_top_y = 27.2;   // Y of the board's top edge
epd_panel_w = 31.8;
epd_panel_h = 37.3;
epd_panel_t = 1.0;
epd_panel_from_board_top = 1.0;
epd_active = 27.6;        // square active area
epd_active_from_panel_top = 2.2;
window_margin = 0.5;      // extra opening around the active area on each side
panel_pocket = 0.4;       // panel sinks this much into the front plate

/* [Buttons] */
btn_y = -27.8;
btn_pitch = 12.7;         // 5 holes on 2.54 mm perfboard
btn_hole_d = 6.2;
cap_shaft_d = 5.8;
cap_flange_d = 8.6;
cap_flange_t = 1.0;
cap_protrude = 0.9;       // how far a cap stands out of the face
switch_h = 5.0;           // 6x6x5 tactile switch, PCB face to plunger top

/* [Ports on the right wall] */
usb_y = -1.8;             // centre of the ESP32-C3 USB-C receptacle
usb_z = 7.6;
usb_w = 9.8;
usb_hgt = 4.4;
switch_y = 21.9;          // slide switch lever slot
switch_z = 8.5;
switch_slot_w = 4.6;
switch_slot_h = 2.2;

/* [Fasteners] */
screw_hole_d = 1.7;       // M2 self-tapping into the boss
screw_clear_d = 2.4;
screw_head_d = 4.4;
boss_d = 5.0;
lanyard_d = 3.6;
lanyard_pos = [16, 30.4];

/* [Quality] */
$fn = 64;

// ---------------- derived ----------------
split_z = body_d - lid_t;
inner_w = body_w - 2 * wall;
inner_h = body_h - 2 * wall;
inner_r = corner_r - wall;
panel_top_y = epd_board_top_y - epd_panel_from_board_top;
active_cy = panel_top_y - epd_active_from_panel_top - epd_active / 2;
window = epd_active + 2 * window_margin;
board_cy = epd_board_top_y - epd_board_h / 2;
panel_cy = panel_top_y - epd_panel_h / 2;
boss_pos = [[-18.6, 31.2], [18.6, -28.8], [-18.6, -28.8]];
btn_x = [-btn_pitch, 0, btn_pitch];
board_back_z = plate - panel_pocket + epd_panel_t + 0.2 + epd_board_t;
btn_board_front_z = plate + cap_flange_t + 0.1 + switch_h;
eps = 0.01;

// ---------------- helpers ----------------
module rrect(w, h, r) {
  offset(r = r) square([w - 2 * r, h - 2 * r], center = true);
}

module body_solid() {
  cx = body_w / 2 - corner_r;
  cy = body_h / 2 - corner_r;
  hull()
    for (sx = [-1, 1], sy = [-1, 1], z = [edge_r, body_d - edge_r])
      translate([sx * cx, sy * cy, z])
        rotate_extrude($fn = 48) translate([corner_r - edge_r, 0]) circle(r = edge_r, $fn = 24);
}

module cavity() {
  translate([0, 0, plate]) linear_extrude(body_d) rrect(inner_w, inner_h, inner_r);
}

module lanyard_block() {
  intersection() {
    translate([12.2, epd_board_top_y, 0]) cube([body_w / 2 - 12.2, body_h / 2 - epd_board_top_y, split_z]);
    body_solid();
  }
}

module lanyard_hole() {
  translate([lanyard_pos[0], lanyard_pos[1], -1]) cylinder(d = lanyard_d, h = body_d + 2);
  for (z = [0, body_d]) translate([lanyard_pos[0], lanyard_pos[1], z]) cylinder(d1 = lanyard_d + 1.6, d2 = lanyard_d - 0.4, h = 1, center = true);
}

module window_cut() {
  hull() {
    translate([0, active_cy, plate - eps]) linear_extrude(1) rrect(window, window, 0.8);
    translate([0, active_cy, -eps]) linear_extrude(eps) rrect(window + 2 * plate, window + 2 * plate, 0.8 + plate);
  }
  // shallow pocket that locates the glass panel
  translate([0, panel_cy, plate - panel_pocket]) linear_extrude(1) rrect(epd_panel_w + 0.6, epd_panel_h + 0.6, 0.6);
}

module board_ribs() {
  bw = epd_board_w + 0.4;
  bh = epd_board_h + 0.4;
  top = board_cy + bh / 2;
  bot = board_cy - bh / 2;
  h = board_back_z + 0.8 - plate;
  leg = 5;
  t = 1.2;
  translate([0, 0, plate]) linear_extrude(h) {
    // bottom-left, bottom-right
    for (sx = [-1, 1]) {
      translate([sx * (bw / 2 + t / 2), bot + leg / 2 - t]) square([t, leg], center = true);
      translate([sx * (bw / 2 - leg / 2 + t), bot - t / 2]) square([leg, t], center = true);
    }
    // top-left seen from the back (the lanyard block holds the other top corner)
    translate([-(bw / 2 + t / 2), top - leg / 2 + t]) square([t, leg], center = true);
  }
}

module bosses() {
  for (p = boss_pos) translate([p[0], p[1], plate - eps]) cylinder(d = boss_d, h = split_z - plate + eps);
}
module boss_holes() {
  for (p = boss_pos) translate([p[0], p[1], split_z - 10]) cylinder(d = screw_hole_d, h = 10 + eps);
}

module button_posts() {
  for (sx = [-1, 1]) translate([sx * btn_pitch / 2, btn_y, plate - eps]) {
    cylinder(d = 2.8, h = btn_board_front_z - plate + eps);
    cylinder(d = 0.9, h = btn_board_front_z - plate + 1.2);  // locating pin into a perfboard hole
  }
}
module button_holes() {
  for (x = btn_x) translate([x, btn_y, -1]) cylinder(d = btn_hole_d, h = plate + 2);
}

module port_wall_cuts() {  // the wall at -X: right side seen from the front
  // USB-C opening plus a recess for the plug's overmould
  translate([-body_w / 2 + wall + 1, usb_y, usb_z]) rotate([0, -90, 0])
    linear_extrude(wall + 3) rotate(90) rrect(usb_w, usb_hgt, 1.6);
  translate([-body_w / 2 + 0.8, usb_y, usb_z]) rotate([0, -90, 0])
    linear_extrude(3) rotate(90) rrect(12.6, 6.8, 2.4);
  // slide switch lever
  translate([-body_w / 2 + wall + 1, switch_y, switch_z]) rotate([0, -90, 0])
    linear_extrude(wall + 3) rotate(90) rrect(switch_slot_w, switch_slot_h, 0.6);
}

// ---------------- parts ----------------
module front() {
  difference() {
    union() {
      difference() {
        intersection() {
          body_solid();
          translate([-body_w, -body_h, -1]) cube([2 * body_w, 2 * body_h, split_z + 1]);
        }
        cavity();
      }
      intersection() {
        union() { lanyard_block(); bosses(); board_ribs(); button_posts(); }
        translate([-body_w, -body_h, 0]) cube([2 * body_w, 2 * body_h, split_z]);
      }
    }
    window_cut();
    button_holes();
    boss_holes();
    lanyard_hole();
    port_wall_cuts();
    // marks under the buttons, seen from the front: A one dot, B two, C three
    for (i = [0 : 2]) for (j = [0 : i])
      translate([-btn_x[i] + (j - i / 2) * 1.4, btn_y - 5.6, -eps]) cylinder(d = 0.8, h = 0.3, $fn = 12);
  }
}

module lid() {
  lip_h = 1.2;
  lip_w = 1.2;
  gap = 0.25;
  difference() {
    union() {
      intersection() {
        body_solid();
        translate([-body_w, -body_h, split_z]) cube([2 * body_w, 2 * body_h, lid_t + 1]);
      }
      // locating lip that drops into the shell
      difference() {
        translate([0, 0, split_z - lip_h]) linear_extrude(lip_h + eps) difference() {
          rrect(inner_w - 2 * gap, inner_h - 2 * gap, inner_r - gap);
          rrect(inner_w - 2 * gap - 2 * lip_w, inner_h - 2 * gap - 2 * lip_w, max(0.5, inner_r - gap - lip_w));
        }
        for (p = boss_pos) translate([p[0], p[1], split_z - 5]) cylinder(d = boss_d + 0.8, h = 10);
        translate([12.2 - 0.6, epd_board_top_y - 0.6, split_z - 5]) cube([body_w / 2 - 12.2 + 0.6, 20, 10]);
      }
      // corner ribs that keep the battery centred
      bat = [31, 36];
      translate([0, 2, split_z - 1]) linear_extrude(1 + eps)
        for (sx = [-1, 1], sy = [-1, 1]) translate([sx * (bat[0] / 2 + 0.6), sy * (bat[1] / 2 + 0.6)]) {
          translate([-sx * 2, 0]) square([5, 1.2], center = true);
          translate([0, -sy * 2]) square([1.2, 5], center = true);
        }
    }
    for (p = boss_pos) {
      translate([p[0], p[1], split_z - 2]) cylinder(d = screw_clear_d, h = lid_t + 4);
      translate([p[0], p[1], body_d - 0.9]) cylinder(d = screw_head_d, h = 2);
    }
    lanyard_hole();
    // engraved name on the back
    translate([0, 6, body_d - 0.5]) linear_extrude(1)
      text("KIN", size = 9, font = "Liberation Sans:style=Bold", halign = "center", valign = "center");
    translate([0, -6, body_d - 0.4]) linear_extrude(1)
      text("S1 . sebuah kamar kecil", size = 2.6, font = "Liberation Sans", halign = "center", valign = "center");
  }
}

module button_cap() {
  cylinder(d = cap_flange_d, h = cap_flange_t);
  translate([0, 0, cap_flange_t - eps]) cylinder(d = cap_shaft_d, h = plate + cap_protrude - 0.4);
  translate([0, 0, cap_flange_t + plate + cap_protrude - 0.4 - eps])
    scale([1, 1, 0.4 / (cap_shaft_d / 2)]) sphere(d = cap_shaft_d);
}

module buttons() {
  for (i = [0 : 2]) translate([i * 11, 0, 0]) button_cap();
}

// A small, fast print that checks every tight fit before you print the whole case.
module coupon() {
  difference() {
    union() {
      linear_extrude(plate) rrect(44, 26, 3);
      // board width check: the e-paper board must drop in between these two walls
      for (sx = [-1, 1]) translate([sx * (epd_board_w / 2 + 0.2 + 0.6), 4, plate]) linear_extrude(3) square([1.2, 10], center = true);
      // boss with M2 hole
      translate([-14, -7, 0]) cylinder(d = boss_d, h = 8);
      // wall stub with the USB-C opening
      translate([14, -7, 0]) translate([-wall / 2, -7, 0]) cube([wall, 14, usb_z + usb_hgt / 2 + 2]);
    }
    translate([-14, -7, 2]) cylinder(d = screw_hole_d, h = 10);
    translate([0, -7, -1]) cylinder(d = btn_hole_d, h = plate + 2);
    translate([-6, 6, -1]) cylinder(d = lanyard_d, h = plate + 2);
    translate([14 - wall, -7, usb_z]) rotate([0, 90, 0]) linear_extrude(wall * 3) rotate(90) rrect(usb_w, usb_hgt, 1.6);
    translate([7, 6, -1]) linear_extrude(plate + 2) rrect(8, 8, 0.8);  // small window corner check
  }
  translate([0, -18, 0]) button_cap();
}

// ---------------- preview ----------------
module modules_preview() {
  color("#2b2b2b") translate([0, panel_cy, plate - panel_pocket]) linear_extrude(epd_panel_t) rrect(epd_panel_w, epd_panel_h, 0.5);
  color("#d9d9d0") translate([0, active_cy, plate - panel_pocket - 0.01]) linear_extrude(0.05) square(epd_active, center = true);
  color("#1d4f91") translate([0, board_cy, plate - panel_pocket + epd_panel_t + 0.2]) linear_extrude(epd_board_t) square([epd_board_w, epd_board_h], center = true);
  z0 = board_back_z + 0.4;
  color("#222") translate([-21.2, usb_y - 9, z0]) cube([22.5, 18, 1.0]);           // ESP32-C3 SuperMini
  color("#555") translate([-22.0, usb_y - 4.5, z0 + 1.0]) cube([7.4, 9, 3.2]);      // its USB-C
  color("#3a6") translate([3.2, -20.8, z0]) cube([17, 28, 1.6]);                   // TP4056
  color("#a33") translate([-0.3, 8.7, z0]) cube([20.5, 15.5, 1.6]);                // ADXL345
  color("#36a") translate([-14.8, 11.2, z0]) cube([12, 22, 1.6]);                  // PCF8563
  color("#ddd") translate([-21.2, 17.6, z0 + 1]) cube([3.6, 8.6, 3.5]);            // slide switch
  color("#7a5") translate([-12.8, -20.8, z0]) cube([14, 9, 1.6]);                  // MCP1700 board
  color("#b8b8b8") translate([-15.5, 2 - 17.5, split_z - 1 - 5.2]) cube([30, 35, 5]);
  color("#c8a46a") translate([-15.75, btn_y - 5, btn_board_front_z]) cube([31.5, 10, 1.6]);
  for (x = btn_x) color("#333") translate([x - 3, btn_y - 3, btn_board_front_z - switch_h + 1.2]) cube([6, 6, switch_h - 1.2]);
}

if (part == "front") front();
else if (part == "lid") translate([0, 0, body_d]) mirror([0, 0, 1]) lid();  // printed outside face down
else if (part == "buttons") buttons();
else if (part == "coupon") coupon();
else if (part == "assembly") {
  color("#e9e6dc") front();
  color("#d8d4c6") lid();
  for (x = btn_x) color("#f2f0ea") translate([x, btn_y, plate + cap_flange_t]) mirror([0, 0, 1]) button_cap();
}
else if (part == "exploded") {
  color("#e9e6dc") front();
  translate([0, 0, 30]) modules_preview();
  color("#d8d4c6") translate([0, 0, 55]) lid();
  for (x = btn_x) color("#f2f0ea") translate([x, btn_y, -12]) mirror([0, 0, 1]) button_cap();
}
