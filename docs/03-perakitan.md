# 03 · Perakitan

Waktu: ±3–4 jam untuk perakitan pertama, belum termasuk mencetak casing. Tingkat kesulitan: menengah (solder kabel tipis dan satu resistor SMD).

Urutan ini sengaja dibuat supaya setiap bagian sudah diuji **sebelum** masuk casing. Kalau ada yang tidak jalan, kamu tahu persis langkah mana yang bermasalah.

## Perlu solder?

> **Tidak mau menyolder sama sekali?** Rakit [KIN Saku](12-edisi-saku.md): fiturnya sama, semua modul dengan header terpasang, disambung kabel jumper. Badannya lebih besar (62 × 100 × 36 mm).

Untuk S1, **ya**. Badan KIN cuma 19 mm, jadi kabel jumper dan breadboard tidak muat di dalam casing. Semua sambungan akhirnya harus disolder. Kabar baiknya, hampir semuanya solder lubang (through-hole) yang mudah:

| Pekerjaan | Jumlah | Tingkat |
|---|---:|---|
| Solder kabel ke lubang pin modul | ±40 titik | mudah |
| Tombol, resistor, kapasitor di PCB lubang | ±25 titik | mudah |
| Lepas LED kecil di modul | 4–6 buah | sedang (bisa juga dicungkil dengan cutter) |
| Ganti resistor SMD R_PROG di TP4056 ke 4,7 kΩ | 1 buah | **paling sulit** |

### Alat minimal (±Rp100–150 ribu kalau belum punya)

- Solder 40–60 W dengan mata lancip, lebih baik yang suhunya bisa diatur
- Timah 0,6–0,8 mm dan flux pasta
- Multimeter digital, **wajib** untuk mengecek tegangan sebelum baterai disambung
- Pinset, tang potong kecil, dan penyedot timah atau kawat pelepas timah

### Belum pernah menyolder?

1. **Latihan dulu** di sisa PCB lubang: solder 20 titik sampai hasilnya mengilap dan berbentuk kerucut kecil, bukan bola kusam.
2. **Uji dulu tanpa solder.** Langkah 3 di bawah bisa memakai kabel jumper dupont dan header yang ikut dalam kemasan modul. Kamu bisa melihat KIN hidup di layar sebelum menyolder apa pun secara permanen.
3. **Minta bantuan untuk resistor SMD.** Tukang servis HP atau toko elektronik biasanya mau mengganti satu resistor SMD dengan ongkos kecil. Bawa TP4056 dan resistor 4,7 kΩ ukuran 0603 atau 0805. Langkah ini jangan dilewati, karena tanpa itu baterai 500 mAh diisi 1 A, dua kali batas amannya.
4. **Pakai kabel silikon**, bukan kabel kaku. Kabel silikon tidak meleleh kena solder dan mudah dilipat di dalam casing.

## 0. Persiapan

- Baca [11-keselamatan.md](11-keselamatan.md) dulu, terutama bagian baterai LiPo.
- Siapkan semua komponen dari [02-daftar-belanja.md](02-daftar-belanja.md).
- Pasang [PlatformIO](https://platformio.org/install/cli) (atau ekstensi PlatformIO di VS Code) dan Chrome atau Edge desktop.

## 1. Cetak kupon uji (15 menit)

Cetak `hardware/case/stl/kin_s1_coupon.stl` dengan setelan yang sama seperti casing nanti (lihat [06-casing.md](06-casing.md)). Kupon ini mengecek empat ukuran yang paling sering meleset:

- [ ] Papan e-paper masuk di antara dua dinding tanpa dipaksa
- [ ] Sekrup M2×6 masuk ke boss dan menggigit, tidak retak
- [ ] Colokan USB-C masuk lewat lubang dinding sampai penuh
- [ ] Sudut jendela sejajar dengan sudut area aktif layar

Kalau ada yang terlalu sesak atau longgar, ubah angkanya di `kin_case.scad`, render ulang, lalu cetak kupon lagi. Baru setelah lolos, cetak bagian depan, tutup, dan tombol.

## 2. Siapkan modul (30 menit)

1. **TP4056**: lepas resistor R_PROG (`122`) dan ganti dengan 4,7 kΩ. Lepas kedua LED.
2. **SuperMini**: lepas LED daya merah. Jangan pasang pin header.
3. **PCF8563 dan GY-291**: lepas LED kalau ada, dan dudukan baterai koin di PCF8563 kalau ada.
4. **E-paper**: kalau header sudah terpasang, potong kakinya rata di sisi belakang.
5. **Papan tombol**: potong PCB lubang ±40 × 9 mm (16 × 3 lubang). Solder tiga tactile dengan jarak 5 lubang (12,7 mm), lalu tiga resistor 100 kΩ dan jalur GND bersama.
6. **Papan regulator**: potong ±14 × 9 mm. Solder MCP1700, dua kapasitor 1 µF, kapasitor 220 µF, pembagi 1M/1M, dan 100 nF. Lihat tabel di [04-pengawatan.md](04-pengawatan.md#papan-regulator-pcb-lubang-14--9-mm).

Rincian setiap modifikasi ada di [04-pengawatan.md](04-pengawatan.md#modifikasi-sebelum-menyolder).

## 3. Flash firmware dan uji layar (20 menit)

Sambungkan **hanya** e-paper ke ESP32-C3 dengan kabel jumper atau solder sementara (VCC, GND, CLK, DIN, CS, DC, RST, BUSY). Colok USB.

```bash
cd firmware
pio run -e kin-s1 -t upload
pio device monitor
```

Kalau port tidak terdeteksi: tahan tombol BOOT, tekan RESET, lepas BOOT, lalu ulangi upload.

- [ ] Layar menampilkan kamar KIN dengan pesan "Jamku berhenti" (wajar, RTC belum disambung)
- [ ] Ketik `SELFTEST` di monitor serial. Hasilnya harus `SELFTEST 1880201507 OK`

Rincian ada di [05-firmware.md](05-firmware.md).

## 4. Solder semua kabel dan uji di meja (60–90 menit)

Ikuti tabel di [04-pengawatan.md](04-pengawatan.md). Urutan yang disarankan:

1. Papan regulator, TP4056, dioda SS14, dan sakelar (jalur daya)
2. **Ukur dulu** sesuai bagian "Cek sebelum menyambung baterai"
3. Bus I2C: ADXL345 dan PCF8563 (empat kabel bersama: 3V3, GND, SDA, SCL), lalu INT1
4. Papan tombol (5 kabel: 3V3, GND, A, B, C)
5. E-paper (8 kabel)
6. Baterai, paling akhir

Panjang kabel: ukur dengan modul diletakkan di posisi akhirnya di casing (lihat [render bagian dalam](gambar/casing-dalam.png)), lalu tambah 15 mm. Kabel yang terlalu panjang akan sulit dilipat.

Uji di meja dengan baterai, sakelar ON:

- [ ] Ketik `INFO` di serial monitor. `"rtc":true`, `"acc":true`, dan tegangan baterai masuk akal (3600–4200 mV)
- [ ] Tombol A, B, C berfungsi (A turun, B pilih, C kembali)
- [ ] Goyangkan modul ADXL345 saat KIN tidur, maka KIN bangun
- [ ] Cabut USB, tunggu 1 menit. KIN tidur, dan gambar tetap di layar
- [ ] Colok USB lagi. Baterai mulai terisi (ukur arus atau lihat persen naik setelah beberapa menit)

## 5. Masukkan ke casing (30 menit)

Lihat [06-casing.md](06-casing.md#urutan-memasang) untuk urutan dengan gambar. Ringkasnya:

1. Tutup tombol masuk ke lubangnya di muka depan.
2. Papan tombol dipasang ke tiang, dengan pin locator masuk ke lubang PCB.
3. Panel e-paper masuk ke kantong jendela. Bersihkan kaca dan bagian dalam jendela dari debu dulu.
4. Modul diletakkan di belakang papan e-paper sesuai posisi di render, beralas kapton atau double tape. USB-C ESP32 masuk ke lubang dinding kanan (dilihat dari depan), dan tuas sakelar ke celahnya.
5. Baterai ditempel ke tutup dengan busa tipis, di antara rusuk penahan.
6. Pasang tutup, lalu kencangkan tiga sekrup M2×6. **Jangan terlalu kencang**, karena boss plastik bisa pecah.
7. Pasang tali di lubang Ø3,6 mm.

## 6. Setel jam di Meja KIN (2 menit)

1. Buka halaman Meja KIN (folder `web/meja/` atau GitHub Pages proyek ini) di Chrome atau Edge desktop.
2. Colok KIN dengan kabel USB-C data, lalu tekan tombol B supaya KIN bangun.
3. Klik **Sambungkan**, pilih port "USB JTAG/serial debug unit".
4. Klik **Setel ke jam komputer**.

Selesai. KIN sekarang hidup dengan jam yang sama denganmu. Jalankan daftar uji di [09-pengujian.md](09-pengujian.md) sekali, lalu bagikan hasil rakitmu lewat issue template "Laporan rakit" di GitHub.
