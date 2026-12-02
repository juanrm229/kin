// KIN Kartu case: KIN S1 as a wallet card with a card slot and a keyring hole (OpenSCAD 2021.01 or newer)
//
// Render one part, for example:
//   openscad -D 'part="front"' -o stl/kin_kartu_front.stl kin_kartu.scad
// Parts: front, cover, sleeve, buttons, coupon, assembly / inside / exploded / step (previews)
//
// Three layers, front to back:
//   front  - window, buttons and a 5.6 mm deep tray for the modules, laid side by side
//   cover  - 0.8 mm plate that closes the tray
//   sleeve - card slot open on the left short side, thumb notch, keyring hole on the right
// Two M2 screws at the right end hold all three; two pegs on the sleeve pin the left end.
// docs/13-edisi-kartu.md has the layout and build.
//
// Coordinates: the modules below are written as if seen from the FRONT with X to the right and Y up;
// Z runs from the front face (0) to the back. Since the front is looked at from -Z, every part is
// mirrored in X when it is placed (module place), so the finished case reads correctly.

part = "assembly";

/* [Body] */
body_w = 98;
body_h = 60;
corner_r = 5;
edge_r = 1.0;
wall = 1.6;
plate = 1.2;          // front plate
tray_d = 6.8;         // front face to the cover (plate + 5.6 mm for the modules)
cover_t = 0.8;
slot_t = 2.4;         // two or three cards, or one tracker card plus one card
back_t = 1.0;

/* [Cards] */
card_w = 85.6;
card_h = 54.0;
card_gap = 0.5;       // clearance on each side
thumb_r = 11;

/* [E-paper module, same as KIN S1] */
epd_board_w = 33.0;
epd_board_h = 48.0;
epd_panel_w = 31.8;
epd_panel_h = 37.3;
epd_panel_from_board_top = 1.0;
epd_active = 27.6;
epd_active_from_panel_top = 2.2;
window_margin = 0.5;
panel_pocket = 0.4;

/* [Buttons: 6x6x4.3 tactile, legs cut short and wired] */
btn_y = -19;
btn_x0 = -5;          // A; B and C follow to the right
btn_pitch = 11;
cap_shaft_d = 4.8;
btn_hole_d = 5.2;
cap_flange_d = 7.0;
cap_flange_t = 0.8;
cap_protrude = 0.8;
switch_face_z = 2.4;  // plate + flange + a little travel
socket_in = 6.3;
socket_wall = 1.0;
socket_top = 5.2;

/* [Openings] */
usb_x = -2.5;         // ESP32-C3 SuperMini USB-C, through the top wall
usb_z = 4.0;          // centre from the front face; measure your board (see the doc)
usb_w = 9.6;
usb_hgt = 3.8;
sw_y = 10.7;          // slide switch lever, through the right wall (between the ring and a screw)
sw_z = 3.6;
sw_slot = [6.0, 2.2];

/* [Fasteners and keyring] */
screw_x = 44.2;
screw_y = 20;
screw_hole_d = 1.7;
screw_clear_d = 2.4;
screw_head_d = 4.0;
boss_d = 4.6;
ring_x = 44.2;
ring_d = 4.2;
peg_x = -45.5;        // left-end pegs, in the slot's side rails
peg_d = 1.5;
peg_l = 2.6;

$fn = 56;
eps = 0.01;

// ---------------- derived ----------------
body_d = tray_d + cover_t + slot_t + back_t;
inner_w = body_w - 2 * wall;
inner_h = body_h - 2 * wall;
slot_w = card_w + 2 * card_gap;            // along X, open at x = -body_w/2
slot_h = card_h + 2 * card_gap;
slot_end = -body_w / 2 + slot_w;
epd_cx = -body_w / 2 + wall + 0.6 + epd_board_w / 2;
epd_top = epd_board_h / 2;
panel_cy = epd_top - epd_panel_from_board_top - epd_panel_h / 2;
active_cy = epd_top - epd_panel_from_board_top - epd_active_from_panel_top - epd_active / 2;
window = epd_active + 2 * window_margin;
btn_xs = [for (i = [0 : 2]) btn_x0 + i * btn_pitch];
screws = [[screw_x, screw_y], [screw_x, -screw_y]];
peg_y = slot_h / 2 + 1.3;
pegs = [[peg_x, peg_y], [peg_x, -peg_y]];

// ---------------- helpers ----------------
module rrect(w, h, r) { offset(r) square([w - 2 * r, h - 2 * r], center = true); }

module slab(d, front_edge = true, back_edge = true) {
  // rounded outline, softened only on the outer faces
  hull() {
    translate([0, 0, front_edge ? edge_r : 0]) linear_extrude(d - (front_edge ? edge_r : 0) - (back_edge ? edge_r : 0))
      rrect(body_w, body_h, corner_r);
    if (front_edge) linear_extrude(eps) rrect(body_w - 2 * edge_r, body_h - 2 * edge_r, corner_r - edge_r);
    if (back_edge) translate([0, 0, d - eps]) linear_extrude(eps) rrect(body_w - 2 * edge_r, body_h - 2 * edge_r, corner_r - edge_r);
    if (!front_edge) linear_extrude(eps) rrect(body_w, body_h, corner_r);
    if (!back_edge) translate([0, 0, d - eps]) linear_extrude(eps) rrect(body_w, body_h, corner_r);
  }
}

module window_cut() {
  hull() {
    translate([epd_cx, active_cy, plate - panel_pocket - eps]) linear_extrude(1) rrect(window, window, 0.8);
    translate([epd_cx, active_cy, -eps]) linear_extrude(eps) rrect(window + 1.6, window + 1.6, 1.6);
  }
  translate([epd_cx, panel_cy, plate - panel_pocket]) linear_extrude(panel_pocket + eps)
    square([epd_panel_w + 0.4, epd_panel_h + 0.4], center = true);
}

module button_socket() {
  s = socket_in + 2 * socket_wall;
  difference() {
    translate([0, 0, plate - eps]) linear_extrude(socket_top - plate) square([s, s], center = true);
    translate([0, 0, switch_face_z]) linear_extrude(socket_top) square([socket_in, socket_in], center = true);
    translate([0, 0, plate - 1]) cylinder(d = cap_flange_d + 0.6, h = 1 + switch_face_z - plate);
    // leg exits on two sides
    translate([0, 0, switch_face_z + 1.5]) cube([s + 1, 3.2, 3], center = true);
  }
}

module boss(h, d = boss_d, hole = screw_hole_d) {
  difference() { cylinder(d = d, h = h); translate([0, 0, 1]) cylinder(d = hole, h = h); }
}

// ---------------- parts ----------------
module front() {
  difference() {
    union() {
      difference() {
        slab(tray_d + cover_t, true, false);
        translate([0, 0, plate]) linear_extrude(tray_d) rrect(inner_w, inner_h, corner_r - wall);
        // ledge for the cover
        translate([0, 0, tray_d]) linear_extrude(cover_t + 1) rrect(inner_w + 0.8, inner_h + 0.8, corner_r - wall + 0.4);
      }
      for (p = screws) translate([p[0], p[1], plate - eps]) boss(tray_d - plate + eps);
      translate([ring_x, 0, plate - eps]) cylinder(d = ring_d + 3.2, h = tray_d - plate + eps);
      for (p = pegs) translate([p[0], p[1], plate - eps]) cylinder(d = 3.8, h = tray_d - plate + eps);
      for (x = btn_xs) translate([x, btn_y, 0]) button_socket();
      // rails that keep the e-paper board square behind the window
      for (s = [-1, 1]) translate([epd_cx + s * (epd_board_w / 2 + 0.8), 0, plate - eps])
        linear_extrude(2.6) square([1.2, epd_board_h - 12], center = true);
    }
    window_cut();
    for (x = btn_xs) translate([x, btn_y, -1]) cylinder(d = btn_hole_d, h = plate + 2);
    // A one dot, B two, C three
    for (i = [0 : 2]) for (j = [0 : i]) translate([btn_xs[i] + (j - i / 2) * 1.5, btn_y - 5.4, -eps]) cylinder(d = 0.9, h = 0.35);
    // keyring hole
    translate([ring_x, 0, -1]) cylinder(d = ring_d, h = body_d + 2);
    // sockets for the sleeve's pegs (press fit; a drop of glue if loose)
    for (p = pegs) translate([p[0], p[1], tray_d - 3]) cylinder(d = peg_d + 0.05, h = 5);
    // USB-C through the top wall, slide switch through the right wall
    translate([usb_x, body_h / 2 - wall - 1, usb_z]) rotate([-90, 0, 0]) linear_extrude(wall + 2) rrect(usb_w, usb_hgt, 1.4);
    translate([body_w / 2 - wall - 1, sw_y, sw_z]) rotate([0, 90, 0]) linear_extrude(wall + 2) square([sw_slot[1], sw_slot[0]], center = true);
    // name, debossed on the front
    translate([30, 21, -eps]) linear_extrude(0.4)
      text("KIN", size = 6.5, font = "Liberation Sans:style=Bold", halign = "center", valign = "center");
  }
}

module cover() {
  gap = 0.2;
  difference() {
    linear_extrude(cover_t) rrect(inner_w + 0.8 - 2 * gap, inner_h + 0.8 - 2 * gap, corner_r - wall + 0.4 - gap);
    for (p = pegs) translate([p[0], p[1], -1]) cylinder(d = peg_d + 0.3, h = cover_t + 2);
    for (p = screws) translate([p[0], p[1], -1]) cylinder(d = screw_clear_d, h = cover_t + 2);
    translate([ring_x, 0, -1]) cylinder(d = ring_d, h = cover_t + 2);
  }
}

module sleeve() {
  // printed back face down: no bridges, no supports
  for (p = pegs) translate([p[0], p[1], -(cover_t + peg_l)]) cylinder(d = peg_d, h = cover_t + peg_l + eps);
  difference() {
    slab(slot_t + back_t, false, true);
    // the slot, open on the left short side
    translate([-body_w / 2 - 1, -slot_h / 2, -eps]) cube([slot_w + 1, slot_h, slot_t + eps]);
    translate([slot_end - 3.2, 0, -eps]) linear_extrude(slot_t + eps) rrect(6.4, slot_h, 3.2);   // rounded inner corners
    // thumb notch to push the cards out
    translate([-body_w / 2, 0, -1]) cylinder(r = thumb_r, h = slot_t + back_t + 2);
    for (p = screws) {
      translate([p[0], p[1], -1]) cylinder(d = screw_clear_d, h = body_d);
      translate([p[0], p[1], slot_t + back_t - 1.0]) cylinder(d = screw_head_d, h = 2);
    }
    translate([ring_x, 0, -1]) cylinder(d = ring_d, h = body_d);
    // back face text, reads correctly seen from the back
    translate([4, 6, slot_t + back_t - 0.35]) linear_extrude(1) mirror([1, 0, 0])
      text("KIN", size = 8, font = "Liberation Sans:style=Bold", halign = "center", valign = "center");
    translate([4, -5, slot_t + back_t - 0.35]) linear_extrude(1) mirror([1, 0, 0])
      text("kartu . kalau aku hilang, lihat layarku", size = 2.6, font = "Liberation Sans", halign = "center", valign = "center");
  }
}

module button_cap() {
  cylinder(d = cap_flange_d, h = cap_flange_t);
  cylinder(d = cap_shaft_d, h = cap_flange_t + plate + cap_protrude - 0.2);
  translate([0, 0, cap_flange_t + plate + cap_protrude - 0.2]) cylinder(d1 = cap_shaft_d, d2 = cap_shaft_d - 0.8, h = 0.2);
}
module buttons() { for (i = [0 : 2]) translate([i * 10, 0, 0]) button_cap(); }

// quick print: one button socket, a screw boss, the USB opening and a slot sample
module coupon() {
  difference() {
    union() {
      linear_extrude(plate) rrect(34, 20, 3);
      translate([-8, 0, 0]) button_socket();
      translate([8, 4, plate - eps]) boss(tray_d - plate);
      translate([-17, 10 - wall, 0]) cube([34, wall, tray_d]);
    }
    translate([-8, 0, -1]) cylinder(d = btn_hole_d, h = plate + 2);
    translate([8, 10 - wall - 1, usb_z]) rotate([-90, 0, 0]) linear_extrude(wall + 2) rrect(usb_w, usb_hgt, 1.4);
  }
}

// ---------------- preview ----------------
module epd_preview() {
  color("#eee") translate([epd_cx, 0, plate + 1.0 - panel_pocket]) linear_extrude(1.2) square([epd_board_w, epd_board_h], center = true);
  color("#bbb") translate([epd_cx, panel_cy, plate - panel_pocket]) linear_extrude(1.0) square([epd_panel_w, epd_panel_h], center = true);
}
module tactiles_preview() { for (x = btn_xs) color("#333") translate([x - 3, btn_y - 3, switch_face_z]) cube([6, 6, 3.5]); }
module caps_preview() { for (x = btn_xs) color("#555") translate([x, btn_y, plate + cap_flange_t]) mirror([0, 0, 1]) button_cap(); }
module boards_preview() {
  z0 = plate;
  // top row: ESP32-C3 SuperMini (USB-C up)
  color("#222") translate([usb_x, inner_h / 2 - 11.25 - 0.3, z0 + 1.6]) linear_extrude(1.0) square([18, 22.5], center = true);
  color("#777") translate([usb_x - 4.5, inner_h / 2 - 7.2, usb_z - 1.6]) cube([9, 7.2, 3.2]);
  // middle row: TP4056 and PCF8563
  color("#36c") translate([1, -4.3, z0 + 0.4]) linear_extrude(1.6) square([26, 17], center = true);
  color("#2a6") translate([29, -2.5, z0 + 0.4]) linear_extrude(1.6) square([22, 13], center = true);   // PCF8563, coin holder removed
  // bottom row: the ADXL345
  color("#a33") translate([31.5, -20, z0 + 0.4]) linear_extrude(1.6) square([20, 15.5], center = true);
  // slide switch
  color("#999") translate([body_w / 2 - wall - 3.6, sw_y - 4.3, sw_z - 1.75]) cube([3.6, 8.6, 3.5]);
}
module battery_preview() { color("#c84") translate([25.5, 14.4, plate + 0.2]) linear_extrude(5.0) square([30, 20], center = true); }
module modules_preview() { epd_preview(); boards_preview(); battery_preview(); tactiles_preview(); }
module screws_preview() {
  for (p = screws) color("#888") translate([p[0], p[1], body_d - 0.9]) {
    cylinder(d = screw_head_d - 0.3, h = 0.9);
    translate([0, 0, -8]) cylinder(d = 2, h = 8);
  }
}
module cards_preview() {
  color("#e9c46a") translate([-body_w / 2 + card_gap + 2, 0, tray_d + cover_t + 0.2]) linear_extrude(0.76) translate([card_w / 2, 0]) rrect(card_w, card_h, 3.2);
  color("#6aa1e9") translate([-body_w / 2 + card_gap + 2, 0, tray_d + cover_t + 1.0]) linear_extrude(0.76) translate([card_w / 2, 0]) rrect(card_w, card_h, 3.2);
}

// build steps for docs/15-rakit-kartu.md, seen from the back with the tray open: part = "step", step = 1..7
step = 1;
module step_preview(n) {
  color("#e8e6df") front();
  if (n >= 2) { caps_preview(); tactiles_preview(); }
  if (n >= 3) epd_preview();
  if (n >= 4) boards_preview();
  if (n >= 5) battery_preview();
  if (n >= 6) color("#cfcabe") translate([0, 0, tray_d]) cover();
  if (n >= 7) { color("#d9d6cc") translate([0, 0, tray_d + cover_t]) sleeve(); screws_preview(); }
}

module place() mirror([1, 0, 0]) children();

place() if (part == "front") front();
else if (part == "cover") cover();
else if (part == "sleeve") translate([0, 0, slot_t + back_t]) mirror([0, 0, 1]) sleeve();   // back face down
else if (part == "buttons") buttons();
else if (part == "coupon") coupon();
else if (part == "step") step_preview(step);
else if (part == "inside") {
  color("#e8e6df") front();
  modules_preview();
  caps_preview();
} else if (part == "exploded") {
  color("#e8e6df") front();
  translate([0, 0, 14]) modules_preview();
  color("#cfcabe") translate([0, 0, tray_d + 30]) cover();
  translate([-60, 0, tray_d + cover_t + 42]) cards_preview();
  color("#d9d6cc") translate([0, 0, tray_d + cover_t + 52]) sleeve();
  for (x = btn_xs) color("#555") translate([x, btn_y, -12]) button_cap();
} else {
  color("#e8e6df") front();
  modules_preview();
  color("#cfcabe", 0.5) translate([0, 0, tray_d]) cover();
  cards_preview();
  color("#d9d6cc", 0.4) translate([0, 0, tray_d + cover_t]) sleeve();
  caps_preview();
}

echo(str("KIN Kartu: ", body_w, " x ", body_h, " x ", body_d, " mm, slot ", slot_t, " mm"));
