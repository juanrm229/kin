// KIN Kartu case: KIN S1 as a wallet card with a card slot and a keyring hole (OpenSCAD 2021.01 or newer)
//
// Render one part, for example:
//   openscad -D 'part="front"' -o stl/kin_kartu_front.stl kin_kartu.scad
// Parts: front, cover, sleeve, buttons, coupon, assembly / inside / exploded / step (previews)
//
// Three layers, front to back:
//   front  - window, buttons and a 6.2 mm deep tray for the modules, laid side by side
//   cover  - 0.8 mm plate that closes the tray and backs the three tactile switches
//   sleeve - card slot open on the left short side, thumb notch, keyring hole on the right
// Two M2 screws at the right end hold all three; two pegs on the sleeve pin the left end.
// docs/13-edisi-kartu.md has the layout, docs/15-rakit-kartu.md the build.
//
// Every module is sized from the largest board seen in the shop listings (see "Modules"). The fit
// checks near the end of the derived section stop the render if any change makes something collide,
// poke out of the tray, stand taller than the tray, or leave a wall too thin.
//
// Coordinates: the modules below are written as if seen from the FRONT with X to the right and Y up;
// Z runs from the front face (0) to the back. Since the front is looked at from -Z, every part is
// mirrored in X when it is placed (module place), so the finished case reads correctly.

part = "assembly";

/* [Body] */
body_w = 98;
body_h = 66;
corner_r = 5;
edge_r = 1.0;
wall = 1.6;
plate = 1.2;          // front plate
tray_d = 7.4;         // front face to the cover (plate + 6.2 mm for the modules)
cover_t = 0.8;
slot_t = 2.8;         // three cards, or one tracker card (max 2.0 mm) plus one card
back_t = 1.0;

/* [Cards] */
card_w = 85.6;
card_h = 54.0;
card_t = 0.76;
tracker_t = 2.0;
card_gap = 0.5;       // clearance on each side
thumb_r = 11;

/* [Modules: largest size seen in the listings, in mm] */
tape_t = 0.5;         // double-sided foam tape under each board
wire_t = 0.6;         // 30 AWG silicone wire routed flat over a board
esp_size = [18.0, 22.52];     // ESP32-C3 SuperMini
esp_pcb_t = 1.0;
usbc = [8.94, 7.35, 3.26];    // USB-C receptacle on the SuperMini: width, depth, height
tp_size = [29.0, 17.5];       // TP4056 Type-C with DW01, USB-C overhang included
tp_h = 4.9;
pcf_size = [43.0, 18.0];      // long PCF8563 board (Fortuna Jogja), coin holder desoldered
pcf_h = 3.5;
acc_size = [20.5, 16.0];      // GY-291 ADXL345
acc_h = 2.8;
bat_size = [32.0, 21.0];      // LiPo 502030, PCM included
bat_h = 5.2;
mod_gap = 1.0;        // between boards, for wires and a little slop

/* [E-paper module, same as KIN S1] */
epd_board_w = 33.0;
epd_board_h = 48.0;
epd_back_h = 1.5;     // parts and FPC connector on the back of the board
epd_panel_w = 31.8;
epd_panel_h = 37.3;
epd_panel_t = 1.0;
epd_board_t = 1.2;
epd_panel_from_board_top = 1.0;
epd_active = 27.6;
epd_active_from_panel_top = 2.2;
window_margin = 0.5;
panel_pocket = 0.4;

/* [Buttons: 6x6x4.3 tactile under the screen, legs bent flat and wired] */
btn_pitch = 12;
cap_shaft_d = 4.8;
btn_hole_d = 5.2;
cap_flange_d = 7.0;
cap_flange_t = 0.6;
cap_protrude = 0.8;
tact_h = 4.3;         // body plus plunger
tact_body = 3.5;
tact_gap = 0.1;       // between the plunger and the cap at rest, so the switch is never pre-pressed
leg_room = 1.0;       // behind the switch: bent legs and the wire soldered on them
socket_in = 6.3;
socket_wall = 1.0;
presser_d = 3.0;      // pad on the cover that backs each switch
res_d = 2.5;          // 100k pull-up, 1/4 W, laid flat beside its socket
res_l = 7.0;

/* [Openings] */
usb_w = 9.6;          // ESP32-C3 SuperMini USB-C, through the top wall
usb_hgt = 3.8;
sw_y = 10;            // slide switch lever, through the right wall (between the ring and a screw)
sw_body = [3.6, 8.6, 3.5];    // SS12D00: depth to the lever face, length, height
sw_legs = 2.0;        // legs cut to 2 mm
sw_lever = 3.0;       // SS12D00G3
sw_slot = [6.0, 2.2];

/* [Fasteners and keyring] */
screw_x = body_w / 2 - 4.8;
screw_y = body_h / 2 - 10;
screw_l = 8;          // M2x8 self-tapping
screw_hole_d = 1.7;
screw_clear_d = 2.4;
screw_head_d = 4.0;
boss_d = 4.6;
ring_x = screw_x;
ring_d = 4.2;
ring_boss_d = ring_d + 3.2;
peg_x = -body_w / 2 + 5.5;    // left-end pegs, in the slot's side rails
peg_y = body_h / 2 - 1.5;
peg_d = 1.5;
peg_l = 2.6;
peg_boss_d = 3.1;

$fn = 56;
eps = 0.01;

// ---------------- derived ----------------
body_d = tray_d + cover_t + slot_t + back_t;
in_x = body_w / 2 - wall;
in_y = body_h / 2 - wall;
in_r = corner_r - wall;
inner_w = 2 * in_x;
inner_h = 2 * in_y;
slot_w = card_w + 2 * card_gap;            // along X, open at x = -body_w/2
slot_h = card_h + 2 * card_gap;
slot_end = -body_w / 2 + slot_w;

// e-paper in the top left corner (front view), buttons under it
epd_x0 = -in_x + 0.6;
epd_cx = epd_x0 + epd_board_w / 2;
epd_top = in_y - 1.8;
epd_cy = epd_top - epd_board_h / 2;
panel_cy = epd_top - epd_panel_from_board_top - epd_panel_h / 2;
active_cy = epd_top - epd_panel_from_board_top - epd_active_from_panel_top - epd_active / 2;
window = epd_active + 2 * window_margin;
epd_z = plate - panel_pocket + epd_panel_t + epd_board_t + epd_back_h;
rail_off = epd_board_w / 2 + 0.8;          // rail centre from epd_cx, rails 1.2 wide
rail_len = epd_board_h - 12;

socket_s = socket_in + 2 * socket_wall;
switch_face_z = plate + cap_flange_t + tact_gap + (tact_h - tact_body);   // where the switch body sits
tact_back = switch_face_z + tact_body;
socket_top = switch_face_z + 2.2;
presser_l = tray_d - tact_back - 0.1;
btn_y = -in_y + 2.25 + socket_s / 2;
btn_xs = [for (i = [0 : 2]) epd_cx + (i - 1) * btn_pitch];
res_xs = [for (x = btn_xs) x + btn_pitch / 2];

function rect(x0, y0, w, h) = [x0, y0, x0 + w, y0 + h];
function rcx(r) = (r[0] + r[2]) / 2;
function rcy(r) = (r[1] + r[3]) / 2;

// boards, from the top wall down, right of the screen
mid_x0 = epd_cx + rail_off + 0.6 + 0.5;
z_board = plate + tape_t;
esp_r = rect(mid_x0, in_y - 0.3 - esp_size[1], esp_size[0], esp_size[1]);
bat_r = rect(esp_r[2] + mod_gap, in_y - 0.3 - bat_size[1], bat_size[0], bat_size[1]);
pcf_r = rect(mid_x0, esp_r[1] - 1.2 - pcf_size[1], pcf_size[0], pcf_size[1]);
res_r = [for (x = res_xs) [x - res_d / 2 - 0.05, btn_y - res_l / 2, x + res_d / 2 + 0.05, btn_y + res_l / 2]];
tp_r = rect(res_r[2][2] + 0.6, pcf_r[1] - 1.5 - tp_size[1], tp_size[0], tp_size[1]);
acc_r = rect(tp_r[2] + mod_gap, tp_r[1], acc_size[0], acc_size[1]);
sw_r = [in_x - 0.2 - sw_body[0] - sw_legs, sw_y - sw_body[1] / 2, in_x - 0.2, sw_y + sw_body[1] / 2];
sw_z = z_board + sw_body[2] / 2;
// small-part zones (docs/15): Z1 MCP1700, Z2 elko, Z3 divider, Z4 SS14
z1_r = [pcf_r[2] + mod_gap, pcf_r[1], ring_x - ring_boss_d / 2 - 0.6, pcf_r[1] + 9];
z3_r = [z1_r[0], z1_r[3] + 1, z1_r[2], pcf_r[3]];
z2_r = [in_x - 0.4 - 5.6, -screw_y + boss_d / 2 + 0.6, in_x - 0.4, -ring_boss_d / 2 - 0.6];
z4_r = [bat_r[2] + mod_gap, sw_r[3] + 0.8, in_x - 0.4, screw_y - boss_d / 2 - 0.6];

usb_x = rcx(esp_r);
usb_z = z_board + esp_pcb_t + usbc[2] / 2;

screws = [[screw_x, screw_y], [screw_x, -screw_y]];
pegs = [[peg_x, peg_y], [peg_x, -peg_y]];

// [name, rect, top of the part above the front face]
layout = [
  ["epd", [epd_x0, epd_top - epd_board_h, epd_x0 + epd_board_w, epd_top], epd_z],
  ["esp", esp_r, z_board + esp_pcb_t + usbc[2]],
  ["bat", bat_r, z_board + bat_h],
  ["pcf", pcf_r, z_board + pcf_h],
  ["tp", tp_r, z_board + tp_h],
  ["acc", acc_r, z_board + acc_h],
  ["sw", sw_r, z_board + sw_body[2]],
  ["z1", z1_r, z_board + 3.8],         // TO-92 on its flat face
  ["z2", z2_r, plate + 0.1 + 5.0],     // 220 uF, 5 mm diameter, lying down
  ["z3", z3_r, plate + 0.1 + res_d],
  ["z4", z4_r, plate + 0.1 + 2.3],     // SS14 (SMA)
  ["rA", res_r[0], plate + res_d],
  ["rB", res_r[1], plate + res_d],
  ["rC", res_r[2], plate + res_d],
];
sockets = [for (x = btn_xs) [x - socket_s / 2, btn_y - socket_s / 2, x + socket_s / 2, btn_y + socket_s / 2]];
rail_r = [epd_cx + rail_off - 0.6, epd_cy - rail_len / 2, epd_cx + rail_off + 0.6, epd_cy + rail_len / 2];
circles = [   // [name, centre, radius]
  ["screw", screws[0], boss_d / 2], ["screw", screws[1], boss_d / 2],
  ["ring", [ring_x, 0], ring_boss_d / 2],
  ["peg", pegs[0], peg_boss_d / 2], ["peg", pegs[1], peg_boss_d / 2],
];

// ---------------- fit checks ----------------
min_gap = 0.5;        // board to board
min_keep = 0.3;       // board to a boss, socket or rail
min_wall = 0.15;      // board corner to the tray wall
function gap(a, b) = max(b[0] - a[2], a[0] - b[2], b[1] - a[3], a[1] - b[3]);
function cdist(c, r) = let(dx = max(r[0] - c[0], 0, c[0] - r[2]), dy = max(r[1] - c[1], 0, c[1] - r[3])) sqrt(dx * dx + dy * dy);
function in_tray(p, m) = let(cx = max(abs(p[0]) - (in_x - in_r), 0), cy = max(abs(p[1]) - (in_y - in_r), 0))
  abs(p[0]) <= in_x - m && abs(p[1]) <= in_y - m && sqrt(cx * cx + cy * cy) <= in_r - m;
function rect_in_tray(r, m) = in_tray([r[0], r[1]], m) && in_tray([r[2], r[1]], m) && in_tray([r[0], r[3]], m) && in_tray([r[2], r[3]], m);

n_lay = len(layout);
fit_out = [for (l = layout) if (!rect_in_tray(l[1], min_wall)) l[0]];
fit_pairs = [for (i = [0 : n_lay - 2]) for (j = [i + 1 : n_lay - 1])
  if (gap(layout[i][1], layout[j][1]) < min_gap) str(layout[i][0], "/", layout[j][0], " ", gap(layout[i][1], layout[j][1]))];
fit_keep = concat(
  [for (l = layout) for (c = circles) if (cdist(c[1], l[1]) - c[2] < min_keep) str(l[0], "/", c[0])],
  [for (l = layout) for (s = sockets) if (gap(l[1], s) < min_keep) str(l[0], "/socket")],
  [for (l = layout) if (l[0] != "epd" && gap(l[1], rail_r) < min_keep) str(l[0], "/rail")],
  [for (s = sockets) if (!rect_in_tray(s, min_wall)) "socket/wall"]);
fit_tall = [for (l = layout) if (l[2] + (l[0] == "bat" ? 0.3 : wire_t) > tray_d) str(l[0], " ", l[2])];
zone_min = [["z1", z1_r, [6.0, 9.0]], ["z2", z2_r, [5.6, 12.0]], ["z3", z3_r, [6.0, 7.0]], ["z4", z4_r, [5.5, 3.6]]];
fit_small = [for (z = zone_min) if (z[1][2] - z[1][0] < z[2][0] || z[1][3] - z[1][1] < z[2][1]) z[0]];

assert(len(fit_out) == 0, str("Fit: outside the tray: ", fit_out));
assert(len(fit_pairs) == 0, str("Fit: boards too close: ", fit_pairs));
assert(len(fit_keep) == 0, str("Fit: board on a boss, socket or rail: ", fit_keep));
assert(len(fit_tall) == 0, str("Fit: too tall for the tray: ", fit_tall));
assert(len(fit_small) == 0, str("Fit: small-part zone too small: ", fit_small));
assert(tact_back + leg_room <= tray_d, "Fit: no room behind the tactile switches for legs and wires");
assert(presser_l >= 0.4, "Fit: cover pad too short to back the switches");
assert(socket_top < tact_back - 0.5, "Fit: socket walls cover the tactile legs");
assert(slot_t >= tracker_t + card_t && slot_t >= 3 * card_t, "Fit: card slot too thin");
assert(body_h / 2 - (peg_y + peg_d / 2) >= 0.6, "Fit: peg too close to the outside");
assert(peg_y - peg_d / 2 - slot_h / 2 >= 0.6, "Fit: peg breaks into the card slot");
assert(abs(peg_x) <= body_w / 2 - corner_r, "Fit: peg in the rounded corner");
assert((peg_boss_d - peg_d) / 2 >= 0.6, "Fit: peg boss wall too thin");
assert(screw_x - screw_head_d / 2 >= slot_end + 1 && ring_x - ring_d / 2 >= slot_end + 1, "Fit: screw or ring hole in the card slot");
assert(body_d - 1.0 - screw_l >= plate + 1.0, "Fit: screw longer than its boss");
assert(usb_z - usb_hgt / 2 >= plate && usb_z + usb_hgt / 2 <= tray_d, "Fit: USB-C opening outside the tray");
assert(sw_lever - wall - 0.2 >= 1.0, "Fit: switch lever too short to reach through the wall");

// ---------------- helpers ----------------
module rrect(w, h, r) { offset(r) square([w - 2 * r, h - 2 * r], center = true); }
module box(r, z0, h) translate([r[0], r[1], z0]) cube([r[2] - r[0], r[3] - r[1], h]);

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
  difference() {
    translate([0, 0, plate - eps]) linear_extrude(socket_top - plate) square([socket_s, socket_s], center = true);
    translate([0, 0, switch_face_z]) linear_extrude(socket_top) square([socket_in, socket_in], center = true);
    translate([0, 0, plate - 1]) cylinder(d = cap_flange_d + 0.6, h = 1 + switch_face_z - plate);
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
        translate([0, 0, plate]) linear_extrude(tray_d) rrect(inner_w, inner_h, in_r);
        // ledge for the cover
        translate([0, 0, tray_d]) linear_extrude(cover_t + 1) rrect(inner_w + 0.8, inner_h + 0.8, in_r + 0.4);
      }
      for (p = screws) translate([p[0], p[1], plate - eps]) boss(tray_d - plate + eps);
      translate([ring_x, 0, plate - eps]) cylinder(d = ring_boss_d, h = tray_d - plate + eps);
      intersection() {
        for (p = pegs) translate([p[0], p[1], plate - eps]) cylinder(d = peg_boss_d, h = tray_d - plate + eps);
        linear_extrude(tray_d) rrect(body_w - 0.2, body_h - 0.2, corner_r - 0.1);
      }
      for (x = btn_xs) translate([x, btn_y, 0]) button_socket();
      // rails that keep the e-paper board square behind the window
      for (s = [-1, 1]) translate([epd_cx + s * rail_off, epd_cy, plate - eps])
        linear_extrude(2.6) square([1.2, rail_len], center = true);
    }
    window_cut();
    for (x = btn_xs) translate([x, btn_y, -1]) cylinder(d = btn_hole_d, h = plate + 2);
    // A one dot, B two, C three
    for (i = [0 : 2]) for (j = [0 : i]) translate([btn_xs[i] + (j - i / 2) * 1.5, btn_y - 5.0, -eps]) cylinder(d = 0.9, h = 0.35);
    // keyring hole
    translate([ring_x, 0, -1]) cylinder(d = ring_d, h = body_d + 2);
    // sockets for the sleeve's pegs (press fit; a drop of glue if loose)
    for (p = pegs) translate([p[0], p[1], tray_d - 3]) cylinder(d = peg_d + 0.05, h = 5);
    // USB-C through the top wall, slide switch through the right wall
    translate([usb_x, in_y - 1, usb_z]) rotate([-90, 0, 0]) linear_extrude(wall + 2) rrect(usb_w, usb_hgt, 1.4);
    translate([in_x - 1, sw_y, sw_z]) rotate([0, 90, 0]) linear_extrude(wall + 2) square([sw_slot[1], sw_slot[0]], center = true);
    // name, debossed on the front
    translate([24, 18, -eps]) linear_extrude(0.4)
      text("KIN", size = 6.5, font = "Liberation Sans:style=Bold", halign = "center", valign = "center");
  }
}

module cover() {
  // printed as placed here: flat face down, the three pads that back the switches facing the tray
  gap = 0.2;
  difference() {
    linear_extrude(cover_t) rrect(inner_w + 0.8 - 2 * gap, inner_h + 0.8 - 2 * gap, in_r + 0.4 - gap);
    for (p = pegs) translate([p[0], p[1], -1]) cylinder(d = peg_d + 0.3, h = cover_t + 2);
    for (p = screws) translate([p[0], p[1], -1]) cylinder(d = screw_clear_d, h = cover_t + 2);
    translate([ring_x, 0, -1]) cylinder(d = ring_d, h = cover_t + 2);
  }
  for (x = btn_xs) translate([x, btn_y, -presser_l]) cylinder(d = presser_d, h = presser_l + eps);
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

// quick print: one button socket, a screw boss, a peg socket and the USB opening
module coupon() {
  difference() {
    union() {
      linear_extrude(plate) rrect(34, 20, 3);
      translate([-8, 0, 0]) button_socket();
      translate([8, 4, plate - eps]) boss(tray_d - plate);
      translate([-17, 10 - wall, 0]) cube([34, wall, tray_d]);
      translate([8, -5, plate - eps]) cylinder(d = peg_boss_d, h = tray_d - plate);
    }
    translate([-8, 0, -1]) cylinder(d = btn_hole_d, h = plate + 2);
    translate([8, 10 - wall - 1, usb_z]) rotate([-90, 0, 0]) linear_extrude(wall + 2) rrect(usb_w, usb_hgt, 1.4);
    translate([8, -5, tray_d - 3]) cylinder(d = peg_d + 0.05, h = 5);
  }
}

// ---------------- preview ----------------
module epd_preview() {
  color("#eee") translate([epd_cx, epd_cy, plate - panel_pocket + epd_panel_t]) linear_extrude(epd_board_t) square([epd_board_w, epd_board_h], center = true);
  color("#bbb") translate([epd_cx, panel_cy, plate - panel_pocket]) linear_extrude(epd_panel_t) square([epd_panel_w, epd_panel_h], center = true);
}
module tactiles_preview() {
  for (x = btn_xs) color("#333") translate([x - 3, btn_y - 3, switch_face_z]) cube([6, 6, tact_body]);
  for (r = res_r) color("#e9d8a6") translate([rcx(r), r[1] + 0.5, plate + res_d / 2]) rotate([-90, 0, 0]) cylinder(d = res_d, h = res_l - 1);
}
module caps_preview() { for (x = btn_xs) color("#555") translate([x, btn_y, plate + cap_flange_t]) mirror([0, 0, 1]) button_cap(); }
module boards_preview() {
  // ESP32-C3 SuperMini, USB-C up through the top wall
  color("#222") box(esp_r, z_board, esp_pcb_t);
  color("#777") translate([usb_x - usbc[0] / 2, in_y - usbc[1], z_board + esp_pcb_t]) cube(usbc);
  // TP4056, its own USB-C (unused) at the end towards the buttons
  color("#36c") box(tp_r, z_board, 1.6);
  color("#777") translate([tp_r[0], rcy(tp_r) - usbc[0] / 2, z_board + 1.6]) cube([usbc[1], usbc[0], usbc[2]]);
  // PCF8563, the long board without its coin holder
  color("#2a6") box(pcf_r, z_board, 1.6);
  color("#111") translate([pcf_r[2] - 12, rcy(pcf_r) - 2.5, z_board + 1.6]) cube([5, 5, 1.6]);
  // GY-291 ADXL345
  color("#a33") box(acc_r, z_board, 1.6);
  // slide switch
  color("#999") translate([sw_r[2] - sw_body[0], sw_r[1], sw_z - sw_body[2] / 2]) cube(sw_body);
  // small parts, wrapped in kapton
  color("#e9d8a6") {
    translate([rcx(z1_r) - 2.4, z1_r[1] + 0.6, z_board]) cube([4.8, 4.8, 3.8]);
    translate([rcx(z2_r), z2_r[1] + 2, plate + 2.6]) rotate([-90, 0, 0]) cylinder(d = 5, h = 7);
    for (dx = [-1.5, 1.5]) translate([rcx(z3_r) + dx, z3_r[1] + 0.5, plate + res_d / 2]) rotate([-90, 0, 0]) cylinder(d = res_d, h = 6.5);
    translate([rcx(z4_r) - 2.2, rcy(z4_r) - 1.3, plate + 0.1]) cube([4.4, 2.6, 2.3]);
  }
}
module battery_preview() { color("#c84") box(bat_r, z_board, bat_h); }
module modules_preview() { epd_preview(); boards_preview(); battery_preview(); tactiles_preview(); }
module screws_preview() {
  for (p = screws) color("#888") translate([p[0], p[1], body_d - 0.9]) {
    cylinder(d = screw_head_d - 0.3, h = 0.9);
    translate([0, 0, -screw_l]) cylinder(d = 2, h = screw_l);
  }
}
module cards_preview() {
  color("#e9c46a") translate([-body_w / 2 + card_gap + 2, 0, tray_d + cover_t + 0.2]) linear_extrude(card_t) translate([card_w / 2, 0]) rrect(card_w, card_h, 3.2);
  color("#6aa1e9") translate([-body_w / 2 + card_gap + 2, 0, tray_d + cover_t + 1.0]) linear_extrude(card_t) translate([card_w / 2, 0]) rrect(card_w, card_h, 3.2);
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
else if (part == "cover") translate([0, 0, cover_t]) mirror([0, 0, 1]) cover();   // pads up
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

echo(str("KIN Kartu: ", body_w, " x ", body_h, " x ", body_d, " mm, slot ", slot_t, " mm, fit checks passed"));
// layout seen from the BACK (x mirrored), for scripts/gambar-rakit-kartu.py
function back(r) = [-r[2], r[1], -r[0], r[3]];
echo(str("LAYOUT ", [for (l = layout) [l[0], back(l[1])]]));
echo(str("LAYOUT buttons ", [for (x = btn_xs) -x], " y ", btn_y, " sockets ", socket_s, " rail ", back(rail_r),
         " usb ", -usb_x, " z ", usb_z, " sw_y ", sw_y, " screws ", -screw_x, " ", screw_y, " pegs ", -peg_x, " ", peg_y));
