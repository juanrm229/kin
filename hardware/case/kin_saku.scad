// KIN Saku case: the no-solder edition (OpenSCAD 2021.01 or newer)
//
// Render one part, for example:
//   openscad -D 'part="front"' -o stl/kin_saku_front.stl kin_saku.scad
// Parts: front, lid, buttons, coupon, assembly (preview), exploded (preview)
//
// Everything inside is held by printed sockets, double-sided foam tape and a little
// hot glue, so there is nothing to solder. docs/12-edisi-saku.md explains the layout.
//
// Coordinates follow kin_case.scad: Y up, Z from the front face (z = 0) to the back.
// Seen from the BACK, X points right. Seen from the front, the USB-C opening is on the
// right side. (Saku has no lanyard hole: it lives in a pocket or on a desk.)

part = "assembly";

/* [Body] */
body_w = 62;
body_h = 100;
body_d = 36;
corner_r = 10;
edge_r = 2;
wall = 2.0;
plate = 1.8;
lid_t = 1.8;

/* [E-paper module, same as KIN S1] */
epd_board_w = 33.0;
epd_board_h = 48.0;
epd_board_top_y = 46.5;
epd_panel_w = 31.8;
epd_panel_h = 37.3;
epd_panel_from_board_top = 1.0;
epd_active = 27.6;
epd_active_from_panel_top = 2.2;
window_margin = 0.5;
panel_pocket = 0.4;

/* [Buttons: 6x6x5 tactile in printed sockets] */
btn_y = -9;
btn_pitch = 14;
cap_shaft_d = 5.8;
btn_hole_d = 6.2;
cap_flange_d = 8.6;
cap_flange_t = 1.0;
cap_protrude = 0.9;
flange_bore_d = 9.2;
flange_bore_depth = 1.5;   // room for the flange plus the switch travel
plunger_hole_d = 4.6;
switch_face_z = 4.4;       // where the switch body's front face rests
socket_x = 7.6;            // the legs leave the body on these two sides
socket_y = 6.4;
socket_depth = 3.6;
socket_wall = 1.2;

/* [USB-C of the ESP32-C3 on the HW-566 expansion board] */
// Measure after taping the boards in place: centre of the receptacle from the
// body centre (y) and from the front face (z). See docs/12-edisi-saku.md.
usb_y = 23.3;
usb_z = 21.0;
usb_w = 10.4;
usb_hgt = 5.0;

/* [Inside the lid] */
battery_l = 50.5;          // LiPo 503450 / 523450, lying across the body
battery_w = 34.5;
battery_cy = 25.5;
bb_w = 47.5;               // mini breadboard 170 tie points
bb_h = 35.5;
bb_cy = -25;

/* [Fasteners] */
screw_hole_d = 1.7;
screw_clear_d = 2.4;
screw_head_d = 4.4;
boss_d = 5.2;
boss_xy = [25.0, 45.8];   // clears the battery and breadboard corners

$fn = 64;
eps = 0.01;

// ---------------- derived ----------------
inner_w = body_w - 2 * wall;
inner_h = body_h - 2 * wall;
inner_d = body_d - lid_t;
window = epd_active + 2 * window_margin;
panel_cy = epd_board_top_y - epd_panel_from_board_top - epd_panel_h / 2;
active_cy = epd_board_top_y - epd_panel_from_board_top - epd_active_from_panel_top - epd_active / 2;
btn_x = [btn_pitch, 0, -btn_pitch];   // A, B, C from the front (model X is mirrored)
boss_pos = [for (sx = [-1, 1], sy = [-1, 1]) [sx * boss_xy[0], sy * boss_xy[1]]];

// ---------------- helpers ----------------
module rrect(w, h, r) {
  offset(r) square([w - 2 * r, h - 2 * r], center = true);
}

module body_shape(d) {
  hull() {
    translate([0, 0, edge_r]) linear_extrude(d - 2 * edge_r) rrect(body_w, body_h, corner_r);
    linear_extrude(d) rrect(body_w - 2 * edge_r, body_h - 2 * edge_r, corner_r - edge_r);
  }
}

module window_cut() {
  hull() {
    translate([0, active_cy, plate - eps]) linear_extrude(1) rrect(window, window, 0.8);
    translate([0, active_cy, -eps]) linear_extrude(eps) rrect(window + 2 * plate, window + 2 * plate, 0.8 + plate);
  }
  // pocket that locates the glass panel
  translate([0, panel_cy, plate - panel_pocket]) linear_extrude(panel_pocket + eps)
    square([epd_panel_w + 0.4, epd_panel_h + 0.4], center = true);
}

module button_socket() {
  // square-ish socket for the switch body, open at the back for the legs
  difference() {
    translate([0, 0, plate - eps])
      linear_extrude(switch_face_z + socket_depth - plate)
        square([socket_x + 2 * socket_wall, socket_y + 2 * socket_wall], center = true);
    translate([0, 0, switch_face_z]) linear_extrude(socket_depth + 1) square([socket_x, socket_y], center = true);
    translate([0, 0, plate - 1]) cylinder(d = flange_bore_d, h = flange_bore_depth + 1);
    translate([0, 0, plate]) cylinder(d = plunger_hole_d, h = switch_face_z);
    // glue windows on the leg sides
    translate([0, 0, switch_face_z + socket_depth / 2]) cube([socket_x + 3 * socket_wall, 3.0, socket_depth], center = true);
  }
}

module boss(h) {
  difference() {
    cylinder(d = boss_d, h = h);
    translate([0, 0, 2]) cylinder(d = screw_hole_d, h = h);
  }
}

module usb_cut() {
  // opening in the wall at -X (right side seen from the front), with a recess for the plug overmould
  translate([-body_w / 2 - 1, usb_y, usb_z]) rotate([0, 90, 0]) linear_extrude(wall + 2)
    rrect(usb_hgt, usb_w, 1.6);
  translate([-body_w / 2 - 1, usb_y, usb_z]) rotate([0, 90, 0]) linear_extrude(1 + 0.8)
    rrect(usb_hgt + 3, usb_w + 3, 2.6);
}

// ---------------- parts ----------------
module front() {
  difference() {
    union() {
      difference() {
        body_shape(inner_d);
        // hollow
        translate([0, 0, plate]) linear_extrude(inner_d) rrect(inner_w, inner_h, corner_r - wall);
      }
      for (p = boss_pos) translate([p[0], p[1], plate - eps]) boss(inner_d - plate);
      for (x = btn_x) translate([x, btn_y, 0]) button_socket();
      // two rails that keep the e-paper board square in the window
      for (s = [-1, 1]) translate([s * (epd_board_w / 2 + 0.9), epd_board_top_y - epd_board_h / 2, plate - eps])
        linear_extrude(3.2) square([1.4, epd_board_h - 10], center = true);
    }
    window_cut();
    for (i = [0 : 2]) translate([btn_x[i], btn_y, -1]) cylinder(d = btn_hole_d, h = plate + 2);
    // button marks seen from the front: A one dot, B two, C three
    for (i = [0 : 2]) for (j = [0 : i])
      translate([btn_x[i] + (j - i / 2) * 1.6, btn_y - 6.2, -eps]) cylinder(d = 0.9, h = 0.4);
    usb_cut();
  }
}

module lid() {
  gap = 0.25;
  lip_w = 1.2;
  difference() {
    union() {
      intersection() {
        translate([0, 0, -inner_d]) body_shape(body_d);
        linear_extrude(lid_t) square([body_w + 2, body_h + 2], center = true);
      }
      // locating lip that drops into the shell
      translate([0, 0, -1.6]) linear_extrude(1.6 + eps) difference() {
        rrect(inner_w - 2 * gap, inner_h - 2 * gap, corner_r - wall - gap);
        rrect(inner_w - 2 * gap - 2 * lip_w, inner_h - 2 * gap - 2 * lip_w, corner_r - wall - gap - lip_w);
      }
      // side guides for the battery (it is held by foam tape; these just centre it)
      for (sx = [-1, 1]) translate([sx * (battery_l / 2 + 0.6), battery_cy, -3]) linear_extrude(3 + eps) square([1.2, 12], center = true);
      // two guides under the breadboard
      for (sx = [-1, 1]) translate([sx * (bb_w / 4), bb_cy - bb_h / 2 - 0.6, -2]) linear_extrude(2 + eps) square([8, 1.2], center = true);
    }
    for (p = boss_pos) {
      translate([p[0], p[1], -3]) cylinder(d = screw_clear_d, h = lid_t + 4);
      translate([p[0], p[1], lid_t - 1.2]) cylinder(d1 = screw_clear_d, d2 = screw_head_d, h = 1.2 + eps);
      translate([p[0], p[1], -3]) cylinder(d = boss_d + 1, h = 3);   // lip clears the bosses
    }
    // engraved name on the back (reads correctly seen from the back)
    translate([0, 8, lid_t - 0.5]) linear_extrude(1)
      text("KIN", size = 9, font = "Liberation Sans:style=Bold", halign = "center", valign = "center");
    translate([0, -4, lid_t - 0.5]) linear_extrude(1)
      text("saku . tanpa solder", size = 3.2, font = "Liberation Sans", halign = "center", valign = "center");
  }
}

module button_cap() {
  cylinder(d = cap_flange_d, h = cap_flange_t);
  cylinder(d = cap_shaft_d, h = cap_flange_t + plate + cap_protrude - 0.2);
  translate([0, 0, cap_flange_t + plate + cap_protrude - 0.2]) cylinder(d1 = cap_shaft_d, d2 = cap_shaft_d - 0.8, h = 0.2);
}

module buttons() {
  for (i = [0 : 2]) translate([i * 12, 0, 0]) button_cap();
}

// A quick print that checks one button socket, a boss and the USB opening.
module coupon() {
  difference() {
    union() {
      linear_extrude(plate) rrect(40, 22, 3);
      translate([-10, 0, 0]) button_socket();
      translate([8, 4, plate - eps]) boss(8);
      // wall stub with the USB opening
      translate([18, -11, 0]) cube([wall, 22, usb_z + usb_hgt / 2 + 3]);
    }
    translate([-10, 0, -1]) cylinder(d = btn_hole_d, h = plate + 2);
    translate([18 - 1, 0, usb_z]) rotate([0, 90, 0]) linear_extrude(wall + 2) rrect(usb_hgt, usb_w, 1.6);
  }
}

// ---------------- preview ----------------
module modules_preview() {
  // e-paper module
  color("#eee") translate([0, epd_board_top_y - epd_board_h / 2, plate - panel_pocket + 1.0])
    linear_extrude(1.2) square([epd_board_w, epd_board_h], center = true);
  color("#bbb") translate([0, panel_cy, plate - panel_pocket]) linear_extrude(1.0)
    square([epd_panel_w, epd_panel_h], center = true);
  // HW-566 expansion board + ESP32-C3 SuperMini, taped to the back of the e-paper board
  color("#2a6") translate([-body_w / 2 + wall + 0.6 + 18.9, usb_y, 6.1]) linear_extrude(1.6) square([37.8, 22.6], center = true);
  color("#222") translate([-body_w / 2 + wall + 0.6 + 11.25, usb_y, 17.8]) linear_extrude(1.6) square([22.5, 18], center = true);
  color("#555") translate([-body_w / 2 + wall + 0.3, usb_y - 4.5, usb_z - 1.6]) cube([7.4, 9, 3.2]);
  // tactile switches
  for (x = btn_x) color("#333") translate([x - 3, btn_y - 3, switch_face_z]) cube([6, 6, 3.5]);
  // battery and breadboard on the lid
  color("#c84") translate([0, battery_cy, body_d - lid_t - 5]) linear_extrude(5) square([battery_l - 0.5, battery_w - 0.5], center = true);
  color("#f4f4f4") translate([0, bb_cy, body_d - lid_t - 8.5]) linear_extrude(8.5) square([bb_w - 0.5, bb_h - 0.5], center = true);
}

if (part == "front") front();
else if (part == "lid") translate([0, 0, lid_t]) mirror([0, 0, 1]) lid();   // printed outside face down
else if (part == "buttons") buttons();
else if (part == "coupon") coupon();
else if (part == "exploded") {
  color("#e8e6df") front();
  translate([0, 0, 18]) modules_preview();
  color("#d9d6cc") translate([0, 0, inner_d + 40]) lid();
  for (x = btn_x) color("#555") translate([x, btn_y, -14]) button_cap();
} else {
  color("#e8e6df") front();
  modules_preview();
  color("#d9d6cc", 0.35) translate([0, 0, inner_d]) lid();
  // caps sit flange-first behind the front plate, the shaft pokes out by cap_protrude
  for (x = btn_x) color("#555") translate([x, btn_y, plate + cap_flange_t]) mirror([0, 0, 1]) button_cap();
}
