// KIN Kartu Waveshare: a card-sized case for the Waveshare ESP32-S3-ePaper-1.54 (OpenSCAD 2021.01 or newer)
//
// No soldering: the Waveshare board comes assembled (ESP32-S3, 1.54" e-paper, RTC, charger, battery plug).
// It leaves its white box and goes into this 85.6 x 54 mm card, with a battery bay beside it.
//
// Render one part, for example:
//   openscad -D 'part="front"' -o stl/kin_waveshare_front.stl kin_waveshare.scad
// Parts: front, cover, buttons, coupon, assembly / inside / exploded (previews)
//
// Two layers, front to back:
//   front - window, BOOT and PWR caps in the right wall, microSD slot, USB-C in the bottom wall, battery bay
//   cover - 1.0 mm back plate; four tubes clamp the board, the 2x6 header pokes out through a window
// Four M2x10 screws go through the cover, its tubes and the board's own holes into bosses in the front.
// Two pegs on the cover pin the battery end. docs/16-edisi-waveshare.md has the build.
//
// Board geometry comes from Waveshare's own 3D model (esp32-s3-epaper-1.54_3d, STEP, without case),
// published in github.com/waveshareteam/ESP32-S3-ePaper-1.54/04_Hardware/Dimensions. Board coordinates
// (xb, yb, zb) are the STEP's: PCB 0..34 x -4..43.8, top (back) face at zb = 0, display front at zb = -4.5.
//
// Case coordinates: as seen from the FRONT, X right, Y up, Z from the front face (0) to the back.
// module place() mirrors X so the printed parts read correctly, as in kin_kartu.scad.

part = "assembly";

/* [Body] */
body_w = 85.6;        // ISO ID-1, the size of a bank card
body_h = 54.0;
corner_r = 4;
edge_r = 1.0;
wall = 1.6;
plate = 1.2;          // front plate
panel_pocket = 0.4;   // the display glass sits 0.4 mm into the plate
cover_t = 1.0;
clear_back = 0.3;     // between the tallest part on the board and the cover

/* [Waveshare board, from the STEP model, board coordinates in mm] */
pcb = [0, -4, 34, 43.8];          // outline, 1.0 mm thick, corners R1.5
pcb_t = 1.0;
pcb_r = 1.5;
front_stack = 4.5;                // display front to the PCB top face (panel 1.0, foam 2.5, PCB 1.0)
holes = [[3, -2.3], [31, -2.3], [3, 41.7], [31, 41.7]];   // M2, d 2.1
panel = [1.1, 0.78, 32.9, 38.1];  // glass 31.8 x 37.3
fpc_bend = [10.7, -0.8, 25.7, 0.78];   // the display FPC folds round the bottom edge here
active = [3.5, 8.7, 30.5, 35.7];  // 27 x 27 active area
mx_r = [30, 0.7, 34, 35.2];       // the two MX1.25 plugs (battery, speaker) along the right PCB edge
mx_h = 5.5;                       // tallest part once the header is set aside
header_r = [26.35, 10.5, 33.45, 26.24];   // 2x6 female header, SMD
header_h = 9.0;
usb_xb = 16.98;                   // mid-mount USB-C, centred on the PCB top face, mouth at yb = -4
plungers = [[5.5, "PWR"], [16.0, "BOOT"]];   // side switches: tip at xb = -0.55, 3.7 wide, z 0.65..3.01
plunger_tip = -0.55;
plunger_zb = 1.83;
sd_mouth = [21.3, 36.0];          // microSD socket mouth at xb = 0.18, card 0..1.85 above the PCB
sd_h = 1.85;

/* [Battery] */
plug_room = 7.0;      // beyond the PCB edge for the MX1.25 plug and its wire bend

/* [Buttons: printed caps through the right wall] */
cap_shaft_d = 2.8;
cap_hole_d = 3.2;
cap_flange_d = 5.0;
cap_flange_t = 0.6;
cap_gap = 0.15;       // between the flange and the plunger at rest
cap_protrude = 0.6;

/* [Openings] */
usb_w = 9.6;
usb_hgt = 3.8;
sd_w = 12.5;
sd_hgt = 2.4;

/* [Fasteners and keyring] */
screw_l = 10;         // M2x10 self-tapping
screw_hole_d = 1.7;
screw_clear_d = 2.4;
screw_head_d = 3.8;
head_recess = 0.6;
boss_d = 4.0;
tube_d = 3.8;
ring_d = 4.2;
ring_boss_d = ring_d + 3.2;
peg_d = 1.5;
peg_l = 2.6;
peg_boss_d = 3.1;

$fn = 56;
eps = 0.01;

// ---------------- derived ----------------
in_x = body_w / 2 - wall;
in_y = body_h / 2 - wall;
in_r = corner_r - wall;
inner_w = 2 * in_x;
inner_h = 2 * in_y;

// board placement: its switch edge against the right wall (front view), USB-C edge on the bottom wall
X0 = in_x + plunger_tip - cap_gap - cap_flange_t;   // inner right wall at xb = tip - gap - flange
Y0 = -in_y + 0.2 - pcb[1];
Z0 = plate - panel_pocket + front_stack;           // zb = 0 (PCB top) in case z
function bx(x) = X0 - x;
function by(y) = Y0 + y;
function bz(z) = Z0 + z;
function brect(r) = [bx(r[2]), by(r[1]), bx(r[0]), by(r[3])];

tray_d = bz(mx_h) + clear_back;         // front face to the cover
body_d = tray_d + cover_t;
pcb_bottom = bz(-pcb_t);
header_out = bz(header_h) - body_d;     // how far the header stands out of the back

pcb_f = brect(pcb);
panel_f = brect(panel);
fpc_f = brect(fpc_bend);
active_f = brect(active);
header_f = brect(header_r);
mx_f = brect(mx_r);
win_cx = (active_f[0] + active_f[2]) / 2;
win_cy = (active_f[1] + active_f[3]) / 2;
window = active[2] - active[0] + 1.0;
holes_f = [for (h = holes) [bx(h[0]), by(h[1])]];
caps_f = [for (p = plungers) [by(p[0]), p[1]]];
cap_z = bz(plunger_zb);
sd_cy = by((sd_mouth[0] + sd_mouth[1]) / 2);
sd_z = bz(sd_h / 2 + 0.1);
usb_x = bx(usb_xb);
usb_z = bz(0);

ring_x = -body_w / 2 + 4.8;
peg_x = -body_w / 2 + 5.0;
peg_y = body_h / 2 - 1.5;
pegs = [[peg_x, peg_y], [peg_x, -peg_y]];
bay = [ring_x + ring_boss_d / 2 + 0.5, -in_y, pcb_f[0] - plug_room, in_y];
bay_h = tray_d - plate;

// screw: head in its recess on the back, through cover, tube, PCB, into the boss under the PCB
screw_tip = body_d - head_recess - screw_l;
screw_bite = pcb_bottom - screw_tip;
boss_floor = 1.0;

// ---------------- fit checks ----------------
function rc_in_tray(p, m) = let(cx = max(abs(p[0]) - (in_x - in_r), 0), cy = max(abs(p[1]) - (in_y - in_r), 0))
  abs(p[0]) <= in_x - m && abs(p[1]) <= in_y - m && sqrt(cx * cx + cy * cy) <= in_r - m;
pcb_corners = [for (sx = [0, 1]) for (sy = [0, 1])   // the PCB's rounded corners, sampled on the arc
  for (a = [0 : 15 : 90]) let(cx = sx ? pcb_f[2] - pcb_r : pcb_f[0] + pcb_r, cy = sy ? pcb_f[3] - pcb_r : pcb_f[1] + pcb_r)
    [cx + (sx ? 1 : -1) * pcb_r * cos(a), cy + (sy ? 1 : -1) * pcb_r * sin(a)]];
assert(len([for (p = pcb_corners) if (!rc_in_tray(p, 0.05)) p]) == 0, "Fit: board corner hits the tray wall");
assert(pcb_f[2] <= in_x - cap_flange_t - cap_gap + 0.01, "Fit: no room for the button flanges");
assert(pcb_f[1] >= -in_y + 0.15, "Fit: board too low for the bottom wall");
assert(pcb_f[3] <= in_y - 0.5, "Fit: board too tall for the tray");
assert(bay[2] - bay[0] >= 30 && bay[3] - bay[1] >= 40 && bay_h >= 8.5, str("Fit: battery bay too small ", bay));
assert(header_out >= 1.0, "Fit: header would not reach through the cover");
assert(screw_bite >= 2.0, str("Fit: screw bites only ", screw_bite, " mm into its boss"));
assert(screw_tip >= boss_floor + 0.3, "Fit: screw longer than its boss");
assert(cap_z - cap_flange_d / 2 >= plate && cap_z + cap_flange_d / 2 <= tray_d, "Fit: button flange outside the tray");
assert(abs(caps_f[1][0] - caps_f[0][0]) >= cap_flange_d + 1, "Fit: button flanges overlap");
assert(sd_cy - sd_w / 2 >= caps_f[1][0] + cap_flange_d / 2 + 0.6, "Fit: microSD slot runs into the BOOT cap");
assert(usb_z - usb_hgt / 2 >= plate && usb_z + usb_hgt / 2 <= tray_d, "Fit: USB-C opening outside the tray");
assert(min([for (h = holes_f) min(h[1] - (-in_y), in_y - h[1])]) >= -0.5, "Fit: board boss outside the tray");
assert(min([for (h = holes) min(abs(h[1] - panel[1]), abs(h[1] - panel[3]))]) >= boss_d / 2 + 0.2 &&
       min([for (h = holes) max(fpc_bend[0] - h[0], h[0] - fpc_bend[2])]) >= boss_d / 2 + 0.2, "Fit: board boss under the display");
assert(header_f[0] - (bay[2]) >= 0, "Fit: header over the battery bay");

// ---------------- helpers ----------------
module rrect(w, h, r) { offset(r) square([w - 2 * r, h - 2 * r], center = true); }
module box(r, z0, h) translate([r[0], r[1], z0]) cube([r[2] - r[0], r[3] - r[1], h]);
module rbox2d(r, rad) translate([(r[0] + r[2]) / 2, (r[1] + r[3]) / 2]) rrect(r[2] - r[0], r[3] - r[1], rad);

module slab(d, front_edge = true, back_edge = true) {
  hull() {
    translate([0, 0, front_edge ? edge_r : 0]) linear_extrude(d - (front_edge ? edge_r : 0) - (back_edge ? edge_r : 0))
      rrect(body_w, body_h, corner_r);
    if (front_edge) linear_extrude(eps) rrect(body_w - 2 * edge_r, body_h - 2 * edge_r, corner_r - edge_r);
    else linear_extrude(eps) rrect(body_w, body_h, corner_r);
    if (back_edge) translate([0, 0, d - eps]) linear_extrude(eps) rrect(body_w - 2 * edge_r, body_h - 2 * edge_r, corner_r - edge_r);
    else translate([0, 0, d - eps]) linear_extrude(eps) rrect(body_w, body_h, corner_r);
  }
}

module window_cut() {
  hull() {
    translate([win_cx, win_cy, plate - panel_pocket - eps]) linear_extrude(1) rrect(window, window, 0.8);
    translate([win_cx, win_cy, -eps]) linear_extrude(eps) rrect(window + 1.6, window + 1.6, 1.6);
  }
  translate([0, 0, plate - panel_pocket]) linear_extrude(panel_pocket + eps) offset(0.2) { rbox2d(panel_f, 0.5); rbox2d(fpc_f, 0.3); }
}

// ---------------- parts ----------------
module front() {
  difference() {
    union() {
      difference() {
        slab(body_d, true, false);
        translate([0, 0, plate]) linear_extrude(body_d) rrect(inner_w, inner_h, in_r);
        // ledge for the cover
        translate([0, 0, tray_d]) linear_extrude(cover_t + 1) rrect(inner_w + 0.8, inner_h + 0.8, in_r + 0.4);
      }
      // bosses under the board's four holes
      for (h = holes_f) intersection() {
        translate([h[0], h[1], plate - eps]) cylinder(d = boss_d, h = pcb_bottom - plate + eps);
        linear_extrude(body_d) rrect(inner_w + 0.4, inner_h + 0.4, in_r);
      }
      translate([ring_x, 0, plate - eps]) cylinder(d = ring_boss_d, h = tray_d - plate + eps);
      intersection() {
        for (p = pegs) translate([p[0], p[1], plate - eps]) cylinder(d = peg_boss_d, h = tray_d - plate + eps);
        linear_extrude(tray_d) rrect(body_w - 0.2, body_h - 0.2, corner_r - 0.1);
      }
    }
    window_cut();
    for (h = holes_f) translate([h[0], h[1], boss_floor]) cylinder(d = screw_hole_d, h = body_d);
    translate([ring_x, 0, -1]) cylinder(d = ring_d, h = body_d + 2);
    for (p = pegs) translate([p[0], p[1], tray_d - 3]) cylinder(d = peg_d + 0.05, h = 5);
    // BOOT and PWR caps and the microSD slot through the right wall, USB-C through the bottom wall
    for (c = caps_f) translate([in_x - 1, c[0], cap_z]) rotate([0, 90, 0]) cylinder(d = cap_hole_d, h = wall + 2);
    translate([in_x - 1, sd_cy, sd_z]) rotate([0, 90, 0]) linear_extrude(wall + 2) rrect(sd_hgt, sd_w, 0.8);
    translate([usb_x, -in_y + 1, usb_z]) rotate([90, 0, 0]) linear_extrude(wall + 2) rrect(usb_w, usb_hgt, 1.4);
    // labels on the right edge of the front face, next to each cap: one dot BOOT, a ring PWR
    translate([body_w / 2 - 3.2, caps_f[1][0], -eps]) cylinder(d = 1.1, h = 0.35);
    translate([body_w / 2 - 3.2, caps_f[0][0], -eps]) difference() { cylinder(d = 2.0, h = 0.35); cylinder(d = 1.0, h = 1); }
    translate([(-body_w / 2 + pcb_f[0]) / 2, 13, -eps]) linear_extrude(0.4)
      text("KIN", size = 7, font = "Liberation Sans:style=Bold", halign = "center", valign = "center");
  }
}

module cover() {
  // printed as placed here: flat face down, the tubes standing up
  gap = 0.2;
  tube_l = tray_d - bz(0);
  difference() {
    union() {
      linear_extrude(cover_t) rrect(inner_w + 0.8 - 2 * gap, inner_h + 0.8 - 2 * gap, in_r + 0.4 - gap);
      for (h = holes_f) translate([h[0], h[1], -tube_l]) cylinder(d = tube_d, h = tube_l + eps);
      for (p = pegs) translate([p[0], p[1], -peg_l]) cylinder(d = peg_d, h = peg_l + eps);
    }
    for (h = holes_f) {
      translate([h[0], h[1], -tube_l - 1]) cylinder(d = screw_clear_d, h = tube_l + 3);
      translate([h[0], h[1], cover_t - head_recess]) cylinder(d = screw_head_d + 0.4, h = 1);
    }
    translate([ring_x, 0, -1]) cylinder(d = ring_d, h = cover_t + 2);
    // window for the 2x6 header
    translate([0, 0, -1]) linear_extrude(cover_t + 2) offset(0.4) rbox2d(header_f, 0.3);
    // back face text, reads correctly seen from the back
    translate([(bay[0] + bay[2]) / 2, 5, cover_t - 0.35]) linear_extrude(1) mirror([1, 0, 0])
      text("KIN", size = 8, font = "Liberation Sans:style=Bold", halign = "center", valign = "center");
    translate([(bay[0] + bay[2]) / 2, -4, cover_t - 0.35]) linear_extrude(1) mirror([1, 0, 0])
      text("kalau aku hilang,", size = 2.6, font = "Liberation Sans", halign = "center", valign = "center");
    translate([(bay[0] + bay[2]) / 2, -8, cover_t - 0.35]) linear_extrude(1) mirror([1, 0, 0])
      text("lihat layarku", size = 2.6, font = "Liberation Sans", halign = "center", valign = "center");
  }
}

module button_cap() {
  cylinder(d = cap_flange_d, h = cap_flange_t);
  cylinder(d = cap_shaft_d, h = cap_flange_t + wall + cap_protrude - 0.2);
  translate([0, 0, cap_flange_t + wall + cap_protrude - 0.2]) cylinder(d1 = cap_shaft_d, d2 = cap_shaft_d - 0.6, h = 0.2);
}
module buttons() { for (i = [0 : 2]) translate([i * 8, 0, 0]) button_cap(); }   // one spare

// quick print: the right-wall corner with both caps, the microSD slot and one board boss
module coupon() {
  intersection() {
    front();
    translate([in_x - 9, by(-4) - 2, -1]) cube([20, by(38) - by(-4) + 4, body_d + 2]);
  }
}

// ---------------- preview ----------------
module board_preview() {
  color("#2e7d32") difference() {
    translate([0, 0, bz(-pcb_t)]) linear_extrude(pcb_t) rbox2d(pcb_f, pcb_r);
    for (h = holes_f) translate([h[0], h[1], 0]) cylinder(d = 2.1, h = body_d);
  }
  color("#eee") translate([0, 0, plate - panel_pocket]) linear_extrude(1.0) rbox2d(panel_f, 0.3);
  color("#ccc") translate([0, 0, plate - panel_pocket + 1.0]) linear_extrude(front_stack - 1.0 - pcb_t) rbox2d([panel_f[0], by(2.3), panel_f[2], panel_f[3]], 0.3);
  color("#d32f2f") for (y = [[0.7, 8.3], [27.6, 35.2]]) box(brect([30, y[0], 34, y[1]]), bz(0), mx_h);
  color("#1565c0") box(header_f, bz(0), header_h);
  color("#333") box(brect([0.18, 20.61, 15.18, 36.71]), bz(0), sd_h);
  color("#6a1b9a") for (p = plungers) box(brect([plunger_tip, p[0] - 2.3, 3.45, p[0] + 2.3]), bz(0), 3.3);
  color("#999") translate([usb_x - 4.5, -in_y + 0.2, usb_z - 1.62]) cube([9.0, 7.2, 3.24]);
}
module battery_preview() {   // LiPo 803040 shown: 8 x 30 x 40 mm, about 1000 mAh
  color("#c84") translate([(bay[0] + bay[2]) / 2 - 15, -20, plate + 0.5]) cube([30, 40, 8]);
}
module caps_preview() { for (c = caps_f) color("#555") translate([in_x - cap_flange_t, c[0], cap_z]) rotate([0, 90, 0]) button_cap(); }
module screws_preview() {
  for (h = holes_f) color("#888") translate([h[0], h[1], body_d - head_recess]) {
    cylinder(d = screw_head_d - 0.3, h = head_recess);
    translate([0, 0, -screw_l]) cylinder(d = 2, h = screw_l);
  }
}

module place() mirror([1, 0, 0]) children();

place() if (part == "front") front();
else if (part == "cover") translate([0, 0, cover_t]) mirror([0, 0, 1]) cover();   // tubes up
else if (part == "buttons") buttons();
else if (part == "coupon") coupon();
else if (part == "inside") {
  color("#e8e6df") front();
  board_preview();
  battery_preview();
  caps_preview();
} else if (part == "exploded") {
  color("#e8e6df") front();
  translate([0, 0, 16]) { board_preview(); battery_preview(); }
  color("#cfcabe") translate([0, 0, tray_d + 34]) cover();
  translate([0, 0, 52]) screws_preview();
  for (c = caps_f) color("#555") translate([in_x + 10, c[0], cap_z]) rotate([0, 90, 0]) button_cap();
} else if (part == "assembly") {
  color("#e8e6df") front();
  board_preview();
  battery_preview();
  color("#cfcabe", 0.5) translate([0, 0, tray_d]) cover();
  caps_preview();
  screws_preview();
}

echo(str("BOARD_XFORM ", [X0, Y0, Z0]));
echo(str("KIN Kartu Waveshare: ", body_w, " x ", body_h, " x ", body_d, " mm, header out ", header_out,
         " mm, battery bay ", bay[2] - bay[0], " x ", bay[3] - bay[1], " x ", bay_h, " mm, screw bite ", screw_bite, " mm, fit checks passed"));
