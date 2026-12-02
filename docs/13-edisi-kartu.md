# 13 · Edisi Kartu

> KIN setipis dompet kartu. Ada slot untuk kartu, lubang gantungan kunci, dan tanda "kembalikan aku" kalau ia tertinggal.

KIN Kartu adalah KIN S1 yang ditata ulang supaya tipis. Modul dan pengawatannya sama dengan S1, tapi semua modul diletakkan **berdampingan** dalam satu baki setebal 5,6 mm, bukan bertumpuk. Di belakangnya ada slot untuk dua atau tiga kartu (KTP, e-money, kartu pelacak), dan di ujung kanan ada lubang untuk gantungan kunci.

Firmware-nya sama untuk semua edisi, termasuk semua alat Saku: kartu nama, QRIS, jadwal sholat dan kalender, pelacak buku, Lingkar, dan mode hilang. Cara memakainya ada di [14 · Alat Saku](14-saku-alat.md).

![KIN Kartu dari depan](gambar/kartu-depan.png)

| | KIN S1 | KIN Saku | **KIN Kartu** |
|---|---|---|---|
| Ukuran | 46 × 72 × 19 mm | 62 × 100 × 36 mm | **98 × 60 × 11 mm** |
| Cara rakit | solder kabel | tanpa solder | solder kabel tipis (sama dengan S1) |
| Baterai | LiPo 500 mAh | LiPo 1000 mAh | LiPo **250 mAh** (502030) |
| Perkiraan daya tahan | ±2–3 bulan | ±4–5 bulan | ±1–1,5 bulan, lebih lama kalau wajah layarnya kartu atau QRIS |
| Slot kartu | tidak ada | tidak ada | 2–3 kartu biasa, atau 1 kartu pelacak + 1 kartu |
| Gantungan | tali | tidak ada | lubang 4,2 mm untuk ring kunci |
| Modal | ±Rp345 ribu | ±Rp330 ribu | **±Rp291 ribu** (+Rp95 ribu kalau memakai kartu pelacak) |
| Firmware | `pio run -e kin-s1` | `pio run -e kin-saku` | `pio run -e kin-kartu` |

> **Ukurannya sedikit di atas rencana awal (±94 × 58 mm).** Pada 94 × 58 mm, papan pengisi, RTC, dan akselerometer tidak muat berdampingan tanpa saling menindih. 98 × 60 × 11 mm masih seukuran dompet kartu tipis.

> **Status:** belum pernah dirakit. Casing sudah dirender (STL), firmware `kin-kartu` terkompilasi, tes logika alat Saku lulus di Node. Ukuran modul di tokomu bisa berbeda beberapa milimeter, jadi cetak kupon uji dan cocokkan dulu.

## Isi baki

Dilihat dari belakang saat tutup dibuka (layar ada di kanan):

![Isi baki KIN Kartu](gambar/kartu-dalam.png)

Dilihat dari **depan**, dari kiri ke kanan:

| Baris | Kiri | Tengah | Kanan |
|---|---|---|---|
| Atas | e-paper (33 × 48 mm, memanjang dari atas ke bawah) | ESP32-C3 SuperMini, USB-C menghadap dinding atas | LiPo 502030 (30 × 20 × 5 mm) |
| Tengah | (e-paper) | TP4056 (26 × 17 mm) | PCF8563 tanpa dudukan baterai koin (±22 × 13 mm) |
| Bawah | (e-paper) | tombol A, B, C (6×6×4,3 mm di soket cetak) | GY-291 ADXL345 (20 × 15 mm) |
| Ujung kanan | | | sakelar geser di dinding kanan, dua sekrup, lubang ring |

MCP1700 (TO-92) dan kapasitornya diletakkan rebah di celah antara TP4056 dan PCF8563, kakinya dipotong pendek.

![Gambar urai KIN Kartu](gambar/kartu-urai.png)

## Daftar belanja

Sama dengan [daftar belanja S1](02-daftar-belanja.md), kecuali baris yang ditebalkan. Harga *perkiraan* belum dicek langsung.

| No | Komponen | Jml | Harga | Catatan |
|---:|---|---:|---:|---|
| 1 | ESP32-C3 SuperMini, belum disolder header | 1 | Rp21.000 | header tidak dipakai: kabel langsung ke lubang pin |
| 2 | E-paper WeAct 1,54" SSD1681 | 1 | Rp121.000 | **lepas header-nya** atau pilih yang belum dipasang |
| 3 | GY-291 ADXL345 | 1 | Rp24.500 | tanpa header |
| 4 | RTC PCF8563 | 1 | Rp19.700 | **lepas dudukan baterai koin** (terlalu tebal) |
| 5 | TP4056 Type-C dengan proteksi | 1 | Rp6.500 | **ganti R_PROG ke 10 kΩ** (±120 mA, 0,5 C untuk 250 mAh) |
| 6 | **LiPo 502030 250 mAh dengan PCM** | 1 | Rp20.000 | *perkiraan*. Maks. 32 × 21 × 5,2 mm termasuk PCM. Kata kunci `lipo 502030` |
| 7 | MCP1700-3302E | 1 | Rp19.900 | |
| 8 | Kapasitor, resistor, dioda | 1 set | Rp5.000 | sama dengan S1 |
| 9 | **Tactile 6×6×4,3 mm** + sakelar geser SS12D00 | 3 + 1 | Rp4.500 | *perkiraan*. Jangan yang 6×6×5: terlalu tinggi |
| 10 | Kabel silikon 30 AWG | 2 m | Rp8.000 | |
| 11 | **Sekrup M2×8** | 2 | Rp2.000 | *perkiraan* |
| 12 | Ring gantungan kunci kecil | 1 | Rp6.000 | *perkiraan* |
| 13 | Cetak casing PETG (jasa) | ±20 g | Rp25.000 | *perkiraan*. Kirim lima file `kin_kartu_*.stl` |
| 14 | Kapton, double tape tipis 0,5 mm | 1 | Rp8.000 | |
| | **Opsional untuk pelacakan** | | | |
| 15 | Kartu pelacak (Google Find Hub / Apple Find My), mis. TNW TG03 | 1 | Rp95.200 | harga saat dicek 2 Desember 2026. Pastikan tebalnya **≤2 mm** |
| 16 | Stiker NFC NTAG215 **anti-logam** (dengan lapisan ferit) | 1 | Rp5.000 | *perkiraan*. Kata kunci `nfc ntag215 anti metal` |

**Total ±Rp291.100** tanpa ongkir, ±Rp391 ribu dengan kartu pelacak dan stiker NFC. CSV: [hardware/bom/bom-kartu.csv](../hardware/bom/bom-kartu.csv).

## Pengawatan

Sama persis dengan [04 · Pengawatan](04-pengawatan.md): peta pin, jalur daya, dioda SS14, pembagi 1M/1M. Bedanya:

- **R_PROG TP4056 menjadi 10 kΩ**, karena baterainya 250 mAh. Arus isi ±120 mA.
- **Kaki tombol dipotong** sampai tersisa ±1 mm, lalu kabel 30 AWG disolder langsung ke ujungnya. Pull-up 100 kΩ disolder di kaki tombol yang sama.
- **Semua kabel dipotong sependek mungkin** dan dirutekan rata di dasar baki. Dengan baki 5,6 mm, kabel yang bertumpuk tiga lapis sudah membuat tutup tidak rapat.
- **Header e-paper dilepas.** Solder kabel langsung ke lubang pin dari sisi belakang modul, lalu tutup dengan kapton.

## Merakit

### 1. Cetak kupon uji

`stl/kin_kartu_coupon.stl` berisi satu soket tombol, satu boss sekrup, dan potongan dinding dengan lubang USB-C. Cek bahwa tactile 6×6×4,3 duduk rata dan tutup tombolnya bergerak bebas, serta sekrup M2 menggigit di boss.

### 2. Ukur posisi USB-C

Letakkan ESP32-C3 SuperMini rata di meja, komponen menghadap ke atas. Ukur tinggi tengah lubang USB-C dari permukaan meja, lalu tambahkan 1,2 mm (tebal pelat depan) dan tebal busa di bawah papan. Hasilnya adalah `usb_z` di `kin_kartu.scad` (bawaan 4,0 mm). Geser `usb_x` kalau papan tidak bisa diletakkan tepat di posisi bawaan.

### 3. Uji di meja

Rakit semuanya di luar casing dulu, flash `kin-kartu`, dan pastikan tiga tombol, layar, dan Meja KIN bekerja. Cek juga `INFO` menunjukkan `"edition":"kartu"` dan `"rtc":true,"acc":true`.

```powershell
cd firmware
python -m platformio run -e kin-kartu -t upload
```

### 4. Masukkan ke baki

1. Tutup tombol masuk dari dalam, flens dulu. Tactile masuk ke soketnya, kaki menghadap ke samping.
2. E-paper masuk ke kantong kaca di kiri (dilihat dari depan), diapit dua rel. Kaca menghadap jendela.
3. Tempel ESP32, TP4056, PCF8563, dan ADXL345 dengan double tape tipis sesuai tabel di atas. ADXL345 harus menempel rata supaya ketukan Soul Link dan Temu terbaca.
4. Baterai ditempel terakhir, **tidak di atas modul mana pun.** Bungkus sambungan PCM dengan kapton.
5. Sakelar geser masuk dari dalam ke celah di dinding kanan.

### 5. Tutup

Letakkan tutup tipis (`cover`) di ceruk belakang baki. Masukkan dua pasak `sleeve` ke lubang di sudut kiri, lalu kencangkan dua sekrup M2×8 di ujung kanan, yang sekaligus menjepit tutup. Kalau pasaknya longgar, beri setetes lem CA.

Slot kartu terbuka di sisi kiri (dilihat dari depan). Coak setengah lingkaran di belakang dipakai untuk mendorong kartu keluar dengan ibu jari.

### 6. Isi alat Saku di Meja KIN

Buka [Meja KIN](../web/meja/), sambungkan, setel jam, lalu isi bagian **4. Saku**: nama, WhatsApp, IG, QRIS, kota, orang-orang dekat, buku. Pilih wajah layar "Kartu nama" kalau mau KIN tampil sebagai kartu saat tidur.

## Kalau tertinggal atau hilang

KIN Kartu punya beberapa lapis pertolongan. Semuanya opsional, dan yang pertama gratis.

1. **Tanda "HALO, PENEMU!" di layar.** Kalau tidak ada tombol yang ditekan selama 72 jam (bisa diubah di Meja KIN), layar berubah menjadi tanda dengan nama, nomor WhatsApp, QR yang langsung membuka chat ke pemilik, dan pesanmu untuk penemu. Karena layarnya e-paper, **tanda itu tetap terbaca walau baterainya sudah habis.**
2. **Jejak gerak.** Selama mode hilang, setiap kali KIN dipindahkan, akselerometer mencatat waktunya (maksimal 8 catatan). Setelah dibuka dengan kode tombolmu, KIN menceritakan kapan saja ia dipindahkan. Ini bukan lokasi, tapi membantu mengingat: "Selasa 10.15, waktu itu aku masih di kampus."
3. **Kode buka.** Penemu tidak bisa menutup tanda itu tanpa kode 3–8 tombol (bawaan `A B C B`). Ganti kodenya di Meja KIN.
4. **Stiker NFC** (opsional). Tulis link WhatsApp dari Meja KIN ke stiker NTAG215, lalu tempel di sisi belakang. Ponsel penemu cukup ditempelkan. NFC tidak butuh baterai sama sekali.
5. **Kartu pelacak** (opsional). Kartu seperti TNW TG03 masuk ke slot dan ikut jaringan Google Find Hub atau Apple Find My, jadi lokasinya terlihat di ponselmu. KIN sendiri tidak punya GPS dan tidak mengirim lokasi.

> **E-money dan NFC tidak akur.** Kalau slotnya berisi kartu e-money (Flazz, e-Money, Brizzi, TapCash), stiker NFC dan kartu pelacak bisa membuat gerbang tol atau KRL membaca dua kartu sekaligus dan menolak. Pilih salah satu, atau keluarkan e-money saat menempel.

> **Privasi.** Tanda hilang menampilkan nama dan nomormu kepada siapa pun yang memegang KIN. Pakai nomor yang memang boleh dilihat orang lain. Siapa pun yang mencolokkan KIN ke Meja KIN juga bisa membaca isian Saku. Mode hilang adalah tanda "tolong kembalikan", bukan kunci keamanan.

## Daya

Hitungannya mengikuti [08 · Daya](08-daya.md). LiPo 250 mAh yang terpakai ±85%, jadi ±212 mAh.

| Pemakaian | Rata-rata arus | Perkiraan |
|---|---|---|
| Wajah layar kamar, 5 sesi tombol sehari | ±170 µA | ±52 hari |
| Wajah layar kartu atau QRIS (layar tidak digambar ulang tiap 15 menit) | ±120 µA | ±74 hari |
| Pemakaian sering (15 sesi sehari) dan LDO bawaan SuperMini tidak dilepas | ±400 µA | ±22 hari |

Klaim yang dipakai: **±1–1,5 bulan per isi daya.** Belum diukur di perangkat nyata.

## Keselamatan

Semua isi [11 · Keselamatan](11-keselamatan.md) berlaku, ditambah:

- **Jangan disimpan di saku belakang celana.** LiPo tipis yang tertekuk atau terduduki bisa rusak dan panas. Saku depan, tas, atau gantungan kunci lebih aman.
- Jangan ditinggal di dasbor mobil yang terjemur.
- Kalau badan casing terasa menggembung, cabut baterainya dan jangan diisi lagi.

## File

| File | Isi |
|---|---|
| [`hardware/case/kin_kartu.scad`](../hardware/case/kin_kartu.scad) | casing parametrik |
| [`hardware/case/stl/kin_kartu_front.stl`](../hardware/case/stl/kin_kartu_front.stl) | baki dengan muka depan: muka menghadap bed, tanpa support |
| [`hardware/case/stl/kin_kartu_cover.stl`](../hardware/case/stl/kin_kartu_cover.stl) | tutup baki 0,8 mm |
| [`hardware/case/stl/kin_kartu_sleeve.stl`](../hardware/case/stl/kin_kartu_sleeve.stl) | slot kartu: sisi belakang menghadap bed, pasak ke atas |
| [`hardware/case/stl/kin_kartu_buttons.stl`](../hardware/case/stl/kin_kartu_buttons.stl) | 3 tutup tombol |
| [`hardware/case/stl/kin_kartu_coupon.stl`](../hardware/case/stl/kin_kartu_coupon.stl) | kupon uji |
| [`hardware/bom/bom-kartu.csv`](../hardware/bom/bom-kartu.csv) | daftar belanja |
