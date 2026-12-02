# 16 · Edisi Kartu Waveshare

> KIN seukuran kartu ATM tanpa menyolder: papan Waveshare yang sudah jadi, dipindah ke casing cetak setebal 12 mm.

**KIN Kartu Waveshare** memakai papan **Waveshare ESP32-S3-ePaper-1.54**. Papan ini sudah berisi ESP32-S3, layar e-paper 1,54" 200 × 200, RTC, pengisi baterai, dan colokan baterai. Papannya dikeluarkan dari casing putih bawaannya (53 × 39,8 × 16,9 mm), lalu dipasang di casing cetak seukuran kartu ATM dengan ruang baterai di sampingnya. Semua sambungan memakai colokan dan sekrup, tidak ada yang disolder.

![KIN Kartu Waveshare dari depan](gambar/waveshare-depan.png)

| | KIN Kartu | **KIN Kartu Waveshare** |
|---|---|---|
| Ukuran | 98 × 66 × 12 mm | **85,6 × 54 × 12,1 mm** (kartu ATM), header 2×6 menyembul 2,2 mm di belakang |
| Cara rakit | solder kabel tipis | **tanpa solder**: colok baterai, pasang 4 sekrup |
| Otak | ESP32-C3 SuperMini | ESP32-S3 |
| Tombol | A, B, C di bawah layar | BOOT dan PWR di sisi kanan |
| Akselerometer | ADXL345 | tidak ada (bisa ditancapkan ke header, lihat di bawah) |
| Slot kartu | 3 kartu | tidak ada: slot kartu menambah ±4,5 mm |
| Baterai | LiPo 250 mAh | bawaan Model B, atau LiPo sampai 32 × 50 × 9,5 mm (mis. 803040, ±1000 mAh) |
| Gantungan | lubang 4,2 mm | lubang 4,2 mm |
| Modal | ±Rp292 ribu | **±Rp500 ribu** papan + cetak + sekrup |
| Firmware | `pio run -e kin-kartu` | **belum ada**, lihat [Firmware](#firmware) |

> **Status:** belum pernah dirakit. Casing dirancang dari model 3D resmi papan ini (file STEP "tanpa casing" dari GitHub Waveshare, `04_Hardware/Dimensions`). Model papan dimasukkan ke casing dan diuji tabrakan: tidak ada bagian yang menabrak, hanya bersentuhan di boss dan di cekungan kaca layar. Cetak kupon uji dulu.

## Bagian dalam

Dilihat dari belakang saat tutup dibuka:

![Isi KIN Kartu Waveshare](gambar/waveshare-belakang.png)

- **Kanan** (dilihat dari depan): papan Waveshare, layar menghadap jendela. Papan duduk di empat boss pada lubang sekrupnya sendiri.
- **Dinding kanan**: tutup tombol BOOT (atas) dan PWR (bawah), lalu celah microSD di atas BOOT. Di muka depan, BOOT ditandai satu titik dan PWR ditandai cincin kecil.
- **Dinding bawah**: lubang USB-C untuk mengecas dan mengisi firmware.
- **Kiri**: ruang baterai 32,7 × 50,8 × 9,9 mm, lalu lubang gantungan kunci di ujung.
- **Belakang**: tutup 1 mm dengan jendela untuk header 2×6. Header menyembul 2,2 mm dan bisa dipakai sebagai colokan modul tambahan.

![Gambar urai](gambar/waveshare-urai.png)

## Daftar belanja

| No | Barang | Jumlah | Harga | Tempat | Catatan |
|---|---|---|---|---|---|
| 1 | Waveshare ESP32-S3 1.54 inch e-Paper AIoT Development Board, **Model B** (board + battery) | 1 | Rp500.000 | [wirogix](https://www.tokopedia.com/wirogix/esp32-s3-1-54-inch-e-paper-aiot-development-board-1732602045177038514-1737307996644083378) (Kab. Bandung) | pilih yang **tanpa touch**. Model A (Rp474.000) tanpa baterai |
| 2 | Cetak casing PETG: `kin_waveshare_front`, `kin_waveshare_cover`, `kin_waveshare_buttons` | 1 set | *perkiraan* Rp50–100 ribu | jasa cetak 3D | ≤17 g |
| 3 | Sekrup M2×10 tapping (self-tapping), kepala bulat | 4 | *perkiraan* Rp5–10 ribu | toko baut | kepala ≤3,8 mm |
| 4 | Double tape busa tipis | sedikit | | | untuk menahan baterai |

STL siap cetak ada di [`hardware/case/stl`](../hardware/case/stl). Daftar bahan juga ada di [hardware/bom/bom-waveshare.csv](../hardware/bom/bom-waveshare.csv).

> **Baterai lain:** ruang baterainya muat LiPo sampai 32 × 50 × 9,5 mm. Kalau memakai baterai lain, colokannya harus **MX1.25 2 pin** dan **kutubnya harus cocok** dengan tulisan `+BAT-` di papan. Colokan baterai dari toko yang berbeda sering terbalik kutubnya, dan baterai yang terbalik bisa merusak papan. Cek dengan multimeter sebelum dicolok.

## Cetak

| File | Bagian | Posisi di bed |
|---|---|---|
| [`kin_waveshare_coupon.stl`](../hardware/case/stl/kin_waveshare_coupon.stl) | kupon uji: dinding kanan dengan dua lubang tombol, celah microSD, dua boss | **cetak ini dulu**, muka menghadap bed |
| [`kin_waveshare_front.stl`](../hardware/case/stl/kin_waveshare_front.stl) | badan dengan muka depan | muka menghadap bed, tanpa support |
| [`kin_waveshare_cover.stl`](../hardware/case/stl/kin_waveshare_cover.stl) | tutup belakang dengan empat tabung | sisi rata menghadap bed, tabung ke atas |
| [`kin_waveshare_buttons.stl`](../hardware/case/stl/kin_waveshare_buttons.stl) | 3 tutup tombol (1 cadangan) | flens menghadap bed |

PETG, layer 0,12–0,16 mm, 3 dinding, infill 30%. Lubang di dinding samping cukup kecil untuk dicetak tanpa support.

Yang dicek dari kupon uji: tutup tombol masuk dari dalam dan bergerak bebas, lalu sekrup M2 menggigit di boss tanpa membuatnya retak.

## Rakit

1. **Keluarkan papan dari casing putih.** Buka sekrup di belakangnya dan cabut colokan baterai. Angkat papan pelan-pelan bersama layarnya. Layar menempel di papan lewat kabel pita tipis: jangan ditarik atau ditekuk.
2. **Ukur papannya**: harus **34 × 47,8 mm**. Ada dua revisi papan (V1 dan V2, tulisan V2 di pojok kiri atas PCB). Kalau ukuranmu berbeda, ubah `pcb` di `kin_waveshare.scad` lalu render ulang sebelum mencetak.
3. **Tutup tombol**: masukkan dua tutup tombol dari dalam badan ke lubang di dinding kanan. Flensnya di dalam.
4. **Papan**: masukkan dengan layar menghadap jendela, USB-C ke dinding bawah, tombol samping menghadap tutup tombol. Papan duduk rata di empat boss. Cek dari depan: layar pas di jendela, dan kedua tutup tombol bisa ditekan dan berbunyi "klik".
5. **Baterai**: tempel di ruang baterai dengan double tape, lalu colok ke `+BAT-` di tepi papan yang menghadap baterai. Kabelnya dilipat di celah antara papan dan baterai, jangan di atas papan.
6. **Tutup**: header 2×6 masuk ke jendela, dua pasak di ujung baterai masuk ke lubangnya. Pasang empat sekrup M2×10 lewat tutup, tabung, dan lubang papan sampai ke boss. **Kencangkan secukupnya**: kalau terlalu kencang, layar tertekan.
7. **Nyalakan**: tekan dan tahan PWR.

Kalau tutup tidak mau rata, biasanya ada kabel baterai yang terjepit di atas colokan. Rapikan kabelnya dan coba lagi.

## Header 2×6: colokan tanpa solder

Header di belakang berisi pin I2C, 3V3, GND, dan beberapa GPIO. Susunannya tertulis di sebelah header pada papan dan di skema Waveshare. Modul yang **pin header-nya sudah disolder** bisa ditancapkan langsung ke header ini dengan kabel jumper, misalnya:

- **GY-291 ADXL345** di I2C, supaya fitur gerak KIN kembali ada
- satu **tombol** tambahan antara GPIO dan GND, sebagai tombol ketiga

Kalau header tidak dipakai, bisa ditutup selotip supaya tidak tersangkut.

## Firmware

Firmware KIN yang sekarang dibuat untuk ESP32-C3 dengan modul terpisah (`kin-s1`, `kin-saku`, `kin-kartu`). **Untuk papan ini belum ada env firmware-nya.** Sampai ada, papan tetap menjalankan firmware bawaan Waveshare.

Hal yang berbeda dan perlu disesuaikan di firmware:

| | KIN Kartu | Waveshare ESP32-S3-ePaper-1.54 |
|---|---|---|
| Chip | ESP32-C3 | ESP32-S3 |
| E-paper | SPI, pin S1 | DC 10, CS 11, SCK 12, MOSI 13, RST 9, BUSY 8, daya layar GPIO6 (aktif LOW) |
| RTC | PCF8563 di 0x51 | PCF85063 di 0x51 (register berbeda) |
| I2C | pin S1 | SDA 47, SCL 48 |
| Tombol | A, B, C | BOOT GPIO0, PWR GPIO18 |
| Akselerometer | ADXL345 | tidak ada, kecuali ditancapkan ke header |
| Baterai | pembagi tegangan sendiri | pembacaan baterai bawaan papan (VBAT_PWR GPIO17) |

## Mengubah ukuran casing

Semua ukuran ada di bagian atas [`hardware/case/kin_waveshare.scad`](../hardware/case/kin_waveshare.scad). Ukuran papan diambil dari model STEP Waveshare dan memakai koordinat papan yang sama, jadi angka di file bisa dicocokkan langsung dengan model 3D-nya. Setiap kali dirender, OpenSCAD memeriksa sendiri ukurannya: papan menabrak dinding, ruang baterai terlalu kecil, header tidak tembus, sekrup terlalu pendek, atau lubang USB-C keluar dari badan. Kalau ada yang tidak muat, render berhenti dengan pesan `Fit: ...`.

Render ulang STL dan gambar:

```bash
python scripts/render-waveshare.py
```
