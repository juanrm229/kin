# 06 · Casing

Casing KIN S1 terdiri dari empat bagian cetak: muka depan, tutup belakang, tiga tutup tombol, dan kupon uji. Sumbernya satu file parametrik OpenSCAD: [`hardware/case/kin_case.scad`](../hardware/case/kin_case.scad).

| Depan | Dalam | Urai |
|---|---|---|
| ![depan](gambar/casing-depan.png) | ![dalam](gambar/casing-dalam.png) | ![urai](gambar/casing-urai.png) |

Ukuran luar **46 × 72 × 19 mm**, ±45 g setelah terisi.

## File

| File | Bagian | Orientasi cetak | Waktu (perkiraan) |
|---|---|---|---|
| `stl/kin_s1_coupon.stl` | kupon uji | rata di bed | 15 menit |
| `stl/kin_s1_front.stl` | muka depan | **muka menghadap bed** | 2 jam 30 menit |
| `stl/kin_s1_lid.stl` | tutup belakang | sisi luar menghadap bed (sudah dibalik di file) | 40 menit |
| `stl/kin_s1_buttons.stl` | 3 tutup tombol | flens menghadap bed | 10 menit |

## Setelan cetak

| Setelan | Nilai |
|---|---|
| Bahan | PETG (disarankan) atau PLA+ |
| Tinggi layer | 0,2 mm (0,12 mm untuk tutup tombol) |
| Dinding | 3 garis |
| Atas/bawah | 5 layer |
| Infill | 25% gyroid |
| Support | **tidak perlu** |
| Brim | 3 mm untuk muka depan kalau bed kurang lengket |

PETG lebih tahan panas di dalam mobil dan lebih ulet di sekitar lubang tali. PLA biasa bisa melengkung di dalam mobil yang terjemur.

Muka depan dicetak dengan muka menghadap bed sehingga permukaan depannya halus seperti tekstur bed. Bed PEI bertekstur memberi hasil matte yang cocok dengan kesan kertas e-paper.

## Fitur casing

- **Jendela 28,6 × 28,6 mm**: area aktif 27,6 mm ditambah 0,5 mm di tiap sisi, dengan tepi miring supaya tidak menimbulkan bayangan.
- **Kantong panel 0,4 mm**: kaca e-paper duduk sedikit di dalam pelat depan sehingga posisinya terkunci.
- **Rusuk papan**: dua rusuk menahan papan e-paper tepat di belakang panel.
- **Tiang tombol**: tiga tiang dengan pin locator Ø0,9 mm yang masuk ke lubang PCB tombol.
- **Tanda tombol**: titik timbul di bawah tombol (A satu titik, B dua, C tiga) supaya bisa dibedakan dengan jari.
- **Tiga boss M2**: dua di bawah, satu di kiri atas (dilihat dari belakang). Sudut atas yang lain dipakai blok lubang tali.
- **Lubang tali Ø3,6 mm**: menembus seluruh badan di kiri atas (dilihat dari depan), jadi tarikan tali ditahan oleh badan penuh, bukan oleh dinding tipis.
- **Dinding kanan (dilihat dari depan)**: lubang USB-C dengan ceruk untuk badan colokan, dan celah tuas sakelar geser.
- **Tutup**: bibir pengunci yang masuk ke badan, rusuk penahan baterai, dan tulisan timbul "KIN" dan "S1 . sebuah kamar kecil".

## Ukur modulmu dulu

Modul dari penjual yang berbeda bisa berbeda 0,5–1 mm. Ukur dengan jangka sorong, lalu ubah angkanya di bagian atas `kin_case.scad`:

| Parameter | Bawaan | Yang diukur |
|---|---:|---|
| `epd_board_w` × `epd_board_h` | 33,0 × 48,0 | lebar × tinggi papan e-paper |
| `epd_board_top_y` | 27,2 | posisi tepi atas papan (biasanya tidak perlu diubah) |
| `epd_panel_from_board_top` | 1,0 | jarak tepi atas kaca dari tepi atas papan |
| `epd_active_from_panel_top` | 2,2 | jarak tepi atas area gambar dari tepi atas kaca |
| `epd_active` | 27,6 | sisi area gambar |
| `usb_y`, `usb_z` | −1,8, 7,6 | posisi tengah colokan USB-C setelah ESP32 diletakkan |
| `switch_y`, `switch_z` | 21,9, 8,5 | posisi tuas sakelar geser |
| `switch_h` | 5,0 | tinggi tactile dari permukaan PCB ke ujung tombol |
| `screw_hole_d` | 1,7 | perbesar ke 1,8 kalau sekrup terlalu keras, kecilkan ke 1,6 kalau longgar |

Cara termudah mencocokkan USB-C: letakkan ESP32 di posisinya pada muka depan hasil cetak kupon, lalu ukur jarak tengah colokan dari tepi bawah badan dan dari permukaan depan.

## Merender STL

Dengan OpenSCAD 2021.01 atau lebih baru:

```bash
cd hardware/case
openscad -D 'part="front"'   -o stl/kin_s1_front.stl   kin_case.scad
openscad -D 'part="lid"'     -o stl/kin_s1_lid.stl     kin_case.scad
openscad -D 'part="buttons"' -o stl/kin_s1_buttons.stl kin_case.scad
openscad -D 'part="coupon"'  -o stl/kin_s1_coupon.stl  kin_case.scad
```

Atau jalankan `scripts/render-stl.sh` dari akar repo. Untuk melihat rakitan, buka file di OpenSCAD lalu set `part` ke `assembly` atau `exploded` di Customizer.

GitHub Actions (`cad.yml`) merender ulang semua STL setiap kali `kin_case.scad` berubah dan menyimpannya sebagai artefak.

## Urutan memasang

Lihat muka depan dari belakang (bagian dalam menghadapmu):

1. **Tutup tombol**: masukkan dari dalam, flens di sisi dalam.
2. **Papan tombol**: tactile menghadap ke depan. Pin locator di tiang masuk ke lubang PCB. Tekan sampai rata.
3. **Panel e-paper**: kaca masuk ke kantong jendela, papan di antara rusuk. Kabel fleksibel di sisi bawah, dilipat ke belakang papan dengan lembut. **Jangan menekuk kabel fleksibel tajam.**
4. **Modul**: di belakang papan e-paper, beralas kapton. ESP32 di dinding port dengan USB-C masuk ke lubang. PCF8563 di atasnya, sakelar di celah atas. ADXL345 dan TP4056 di sisi lain. Papan regulator di bawah ESP32. Lihat render `exploded`.
5. **Baterai**: tempel ke tutup di antara rusuk dengan busa double tape. Kabel baterai di sisi TP4056.
6. **Tutup**: bibir masuk ke badan. Kencangkan tiga sekrup secukupnya.

## Variasi

- **Warna**: muka depan putih tulang atau abu terang paling cocok dengan e-paper. Tutup boleh berbeda warna.
- **Tombol transparan**: cetak tutup tombol dengan PETG bening untuk kesan "kerikil".
- **Ukuran lain**: semua bagian dihitung dari parameter, jadi casing untuk layar atau baterai lain cukup mengubah angka. Kirim PR kalau kamu membuat varian.
