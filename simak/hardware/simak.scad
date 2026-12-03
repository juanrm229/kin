// SIMAK: casing seukuran kartu ATM untuk perekam rapat (OpenSCAD 2021.01 atau lebih baru)
//
// Render satu bagian, misalnya:
//   openscad -D 'part="front"' -o stl/simak_front.stl simak.scad
// Bagian: front, cover, cap, coupon, lalu pratinjau assembly / inside / exploded
//
// Dua lapis, dari depan ke belakang:
//   front - pelat muka 1,2 mm dengan dua lubang mikrofon, lubang LED, tombol; dinding; 4 boss sekrup
//   cover - tutup belakang 1,0 mm. Semua modul ditempel ke sini dengan double tape busa,
//           kecuali dua mikrofon yang ditempel di balik pelat muka.
// Empat sekrup M2x10 tapping lewat tutup ke boss.
//
// Koordinat: dilihat dari BELAKANG (dari dalam, tutup dibuka), X ke kanan, Y ke atas, Z dari muka depan (0)
// ke belakang. Dilihat dari depan semuanya tercermin: tombol dan mik A di kiri, USB-C dan mik B di kanan.
//
// UKURAN MODUL BERBEDA ANTAR PENJUAL. Angka di bagian [Modul] adalah ukuran umum, belum diukur dari
// barang yang dibeli. Ukur modulmu dengan jangka sorong, ubah angkanya, render ulang: assert di bawah
// akan berteriak bila ada yang bertabrakan atau keluar casing.

part = "assembly";

/* [Badan] */
body_w = 86;
body_h = 54;
body_t = 11.0;
corner_r = 4;
edge_r = 1.0;
wall = 1.6;
plate = 1.2;
cover_t = 1.0;
inner_z = body_t - plate - cover_t;   // 8,8 mm ruang modul

/* [Modul: [x0, y0, lebar, tinggi, tebal dari tutup], koordinat tengah casing] */
mic_w = 14;           // INMP441, sisi papan
mic_stack = 2.4;      // PCB 1,0 + chip + solderan
mic_b = [-36.5, 10, mic_w, mic_w];   // mik B, kanal kanan (L/R ke 3V3), sisi USB-C
mic_a = [ 22.5, 10, mic_w, mic_w];   // mik A, kanal kiri (L/R ke GND), sisi tombol
mic_port = [7, 7];    // lubang port dari pojok kiri bawah modul (cek: lubang tembus di tengah chip)
esp   = [-41.0, -9.0, 22.5, 18.0, 4.6];   // ESP32-S3 SuperMini, USB-C menempel dinding (x negatif)
sd    = [ 23.0, -16.0, 18.0, 21.0, 4.0];  // modul microSD mini 3,3 V (tanpa regulator)
tp    = [-14.0,  7.0, 28.0, 17.0, 5.0];   // TP4056 Type-C + proteksi (USB-C-nya tidak dipakai)
bat   = [-18.0, -24.9, 40.0, 30.0, 6.0];  // LiPo 603040 600 mAh (6 x 30 x 40)
sw    = [ 25.7, -25.4, 8.6, 3.6, 3.5];    // sakelar geser SS12D00, tuas keluar dinding bawah
btn   = [ 15.0, 12.0, 6.0, 6.0, 5.0];     // tactile 6x6x5
led_c = [-18.0, 15.5];                    // LED merah 3 mm, kubah menyentuh pelat
foam = 0.4;           // double tape busa di bawah modul

/* [Lubang] */
mic_hole_d = 1.2;
led_hole_d = 3.1;
cap_hole_d = 4.4;
cap_shaft_d = 4.0;
cap_flange_d = 7.0;
cap_flange_t = 0.6;
cap_protrude = 0.6;
cap_gap = 0.2;
usb_w = 9.4;
usb_hgt = 3.6;
usb_zc = body_t - cover_t - foam - 1.0 - 1.6;   // tengah colokan dari muka depan
sw_slot = [4.4, 2.0];                            // tuas sakelar

/* [Sekrup] */
screw_hole_d = 1.7;
screw_clear_d = 2.4;
screw_head_d = 3.9;
head_recess = 0.5;
boss_d = 4.6;
boss_xy = [body_w / 2 - wall - 2.3, body_h / 2 - wall - 2.3];

$fn = 40;
iw = body_w - 2 * wall;
ih = body_h - 2 * wall;

// ---------------------------------------------------------------- cek ukuran

function ix(b) = b[0];
function ix2(b) = b[0] + b[2];
function iy(b) = b[1];
function iy2(b) = b[1] + b[3];
function overlap(a, b) = ix(a) < ix2(b) && ix(b) < ix2(a) && iy(a) < iy2(b) && iy(b) < iy2(a);
function inside(b) = ix(b) >= -iw / 2 - 0.01 && ix2(b) <= iw / 2 + 0.01 && iy(b) >= -ih / 2 - 0.01 && iy2(b) <= ih / 2 + 0.01;
boss_boxes = [for (sx = [-1, 1], sy = [-1, 1]) [sx * boss_xy[0] - boss_d / 2, sy * boss_xy[1] - boss_d / 2, boss_d, boss_d]];
modules = [["mik B (sisi USB)", mic_b], ["mik A (sisi tombol)", mic_a], ["ESP32", esp], ["microSD", sd], ["TP4056", tp],
           ["baterai", bat], ["sakelar", sw], ["tombol", btn],
           ["LED", [led_c[0] - 1.6, led_c[1] - 1.6, 3.2, 3.2]]];
for (i = [0 : len(modules) - 1]) {
  assert(inside(modules[i][1]), str(modules[i][0], " keluar dari casing"));
  for (j = [0 : len(modules) - 1]) if (j > i)
    assert(!overlap(modules[i][1], modules[j][1]), str(modules[i][0], " menabrak ", modules[j][0]));
  for (b = boss_boxes) assert(!overlap(modules[i][1], b), str(modules[i][0], " menabrak boss sekrup"));
}
for (m = [esp, sd, tp, bat, sw, btn]) assert(m[4] + foam <= inner_z, "modul terlalu tebal untuk casing");
assert(ix(esp) <= -iw / 2 + 0.6, "USB-C ESP32 harus menempel dinding");
assert(cap_flange_t + cap_gap + btn[4] + foam <= inner_z, "tombol terlalu tinggi");
mic_spacing = (mic_a[0] + mic_port[0]) - (mic_b[0] + mic_port[0]);
echo(str("Jarak lubang mikrofon: ", mic_spacing, " mm  (tulis di simak.txt: jarak_mm=", mic_spacing, ")"));

// ---------------------------------------------------------------- bentuk

module rrect(w, h, r) { offset(r) square([w - 2 * r, h - 2 * r], center = true); }

module shell_outer(t) {
  hull() {
    translate([0, 0, edge_r]) linear_extrude(t - edge_r) rrect(body_w, body_h, corner_r);
    linear_extrude(t) rrect(body_w - 2 * edge_r, body_h - 2 * edge_r, corner_r - edge_r);
  }
}

function mic_hole(m) = [m[0] + mic_port[0], m[1] + mic_port[1]];
function btn_c() = [btn[0] + btn[2] / 2, btn[1] + btn[3] / 2];

module front() {
  depth = body_t - cover_t;
  difference() {
    union() {
      difference() {
        shell_outer(depth);
        translate([0, 0, plate]) linear_extrude(depth) rrect(iw, ih, corner_r - wall);
      }
      // boss
      for (sx = [-1, 1], sy = [-1, 1]) translate([sx * boss_xy[0], sy * boss_xy[1], plate])
        cylinder(d = boss_d, h = inner_z);
      // rangka penahan mikrofon (0,8 mm), papan ditempel dengan busa berlubang
      for (m = [mic_b, mic_a]) translate([m[0] + m[2] / 2, m[1] + m[3] / 2, plate])
        linear_extrude(0.8) difference() {
          square([m[2] + 2.0, m[3] + 2.0], center = true);
          square([m[2] + 0.4, m[3] + 0.4], center = true);
          translate([0, -m[3] / 2 - 1]) square([6, 3], center = true);   // jalan kabel
        }
      // dudukan tutup tombol
      translate([btn_c()[0], btn_c()[1], plate]) linear_extrude(0.8) difference() {
        circle(d = cap_flange_d + 2.0);
        circle(d = cap_flange_d + 0.4);
      }
    }
    // lubang mikrofon + cincin terukir
    for (m = [mic_b, mic_a]) translate([mic_hole(m)[0], mic_hole(m)[1], -1]) {
      cylinder(d = mic_hole_d, h = plate + 2);
      linear_extrude(1.3) difference() { circle(d = 5.0); circle(d = 4.2); }
    }
    translate([led_c[0], led_c[1], -1]) cylinder(d = led_hole_d, h = plate + 2);
    translate([btn_c()[0], btn_c()[1], -1]) cylinder(d = cap_hole_d, h = plate + 2);
    // USB-C di dinding sisi mik B
    translate([-body_w / 2 - 1, esp[1] + esp[3] / 2, usb_zc]) rotate([0, 90, 0])
      linear_extrude(wall + 2) hull() for (s = [-1, 1]) translate([0, s * (usb_w - usb_hgt) / 2]) circle(d = usb_hgt);
    // tuas sakelar di dinding bawah
    translate([sw[0] + sw[2] / 2, -body_h / 2 - 1, body_t - cover_t - foam - sw[4] / 2])
      cube([sw_slot[0], wall + 2, sw_slot[1]], center = false);
    // lubang sekrup di boss
    for (sx = [-1, 1], sy = [-1, 1]) translate([sx * boss_xy[0], sy * boss_xy[1], plate + 0.8])
      cylinder(d = screw_hole_d, h = inner_z);
    // tulisan
    translate([0, -17.5, -0.01]) linear_extrude(0.4) mirror([1, 0])
      text("SIMAK", size = 4.2, font = "Liberation Sans:style=Bold", halign = "center", valign = "center", spacing = 1.25);
  }
}

module cover() {
  difference() {
    translate([0, 0, body_t - cover_t]) linear_extrude(cover_t) rrect(body_w - 0.4, body_h - 0.4, corner_r);
    for (sx = [-1, 1], sy = [-1, 1]) translate([sx * boss_xy[0], sy * boss_xy[1], body_t - cover_t - 1]) {
      cylinder(d = screw_clear_d, h = 3);
      translate([0, 0, 1 + cover_t - head_recess]) cylinder(d = screw_head_d, h = 1);
    }
    // ukiran pengingat di dalam: tempat tiap modul
    for (m = [esp, sd, tp, bat]) translate([m[0], m[1], body_t - cover_t - 0.01])
      linear_extrude(0.2) difference() { square([m[2], m[3]]); offset(-0.5) square([m[2], m[3]]); }
  }
  // tepi penahan dalam dinding, supaya tutup tidak bergeser
  translate([0, 0, body_t - cover_t - 0.8]) linear_extrude(0.8) difference() {
    rrect(iw - 0.3, ih - 0.3, corner_r - wall);
    rrect(iw - 2.3, ih - 2.3, corner_r - wall);
    for (sx = [-1, 1], sy = [-1, 1]) translate([sx * boss_xy[0], sy * boss_xy[1]]) circle(d = boss_d + 1.6);
    translate([-iw / 2, esp[1] + esp[3] / 2]) square([3, usb_w + 2], center = true);
    translate([sw[0] + sw[2] / 2, -ih / 2]) square([sw[2] + 2, 3], center = true);
  }
}

module cap() {
  // dicetak flens di bed; di casing: batang menembus pelat, flens di balik pelat, tangkai ke tombol
  stem = inner_z - foam - btn[4] - cap_flange_t - cap_gap;
  cylinder(d = cap_flange_d, h = cap_flange_t);
  translate([0, 0, cap_flange_t]) cylinder(d = cap_shaft_d, h = plate + cap_protrude, $fn = 48);
  translate([0, 0, -stem]) cylinder(d = 3.0, h = stem);
}

module coupon() {
  // pojok kiri casing: boss, USB-C, satu lubang mik dengan rangka. Cetak dulu, cek pas.
  intersection() {
    front();
    translate([-body_w / 2 - 1, -12, -1]) cube([24, 34, body_t + 2]);
  }
}

// ---------------------------------------------------------------- pratinjau

module box(m, z0, c) { color(c) translate([m[0], m[1], z0 - m[4]]) cube([m[2], m[3], m[4]]); }

module isi(dz = 0) {
  zc = body_t - cover_t - foam + dz;
  box(esp, zc, "#2b6cb0");
  box(sd, zc, "#6b46c1");
  box(tp, zc, "#2f855a");
  box(bat, zc, "#a0aec0");
  box(sw, zc, "#1a202c");
  box(btn, zc, "#1a202c");
  color("#c53030") translate([led_c[0], led_c[1], plate]) cylinder(d = 3, h = zc - plate);
  for (m = [mic_b, mic_a]) color("#d69e2e") translate([m[0], m[1], plate + 0.4]) cube([m[2], m[3], mic_stack]);
}

module place_cap() {
  translate([btn_c()[0], btn_c()[1], plate + cap_flange_t]) rotate([180, 0, 0]) cap();
}

if (part == "front") front();
else if (part == "cover") translate([0, 0, body_t]) rotate([180, 0, 0]) cover();
else if (part == "cap") cap();
else if (part == "coupon") coupon();
else if (part == "inside") { color("#e2e0d8") front(); isi(); place_cap(); }
else if (part == "exploded") {
  color("#e2e0d8") front();
  color("#3a3a3a") place_cap();
  translate([0, 0, 14]) isi();
  translate([0, 0, 30]) color("#cfcbbf") cover();
}
else { color("#e2e0d8") front(); color("#3a3a3a") place_cap(); color("#cfcbbf") cover(); }
