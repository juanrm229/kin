# 02 · Daftar belanja

**Total ±Rp330.000** sebelum ongkir. Kartu microSD tidak perlu dibeli kalau sudah punya (±Rp55.000 lebih hemat).

Harga di bawah adalah **perkiraan** dari pencarian Tokopedia pada 3 Desember 2026, belum dicek per toko seperti daftar belanja KIN. Dua listing yang terlihat saat itu: [INMP441 Rp39.500 di alfaelectro](https://www.tokopedia.com/alfaelectro/inmp441-mems-omnidirectional-microphone-module-i2s-high-precision) dan [ESP32-S3 Super Mini Rp124.000 di mechatron](https://www.tokopedia.com/mechatron/esp32-s3-super-mini-wifi-bluetooth-ble-5-0-tiny-board-esp32-s3-supermini). Banyak toko lain menjual lebih murah. Versi CSV: [`hardware/bom.csv`](../hardware/bom.csv).

## Komponen

| # | Komponen | Jml | Perkiraan | Kata kunci | Catatan |
|---|---|---:|---:|---|---|
| 1 | ESP32-S3 SuperMini | 1 | Rp90.000 | `esp32 s3 super mini` | USB-C, 4 MB flash. Versi dengan atau tanpa PSRAM sama-sama jalan. **Bukan** ESP32-C3 SuperMini (tidak punya USB untuk mode flashdisk). Pilih yang header-nya belum disolder. |
| 2 | Mikrofon INMP441 I2S | 2 | Rp79.000 | `inmp441` | Modul kecil 6 pin (SCK, WS, L/R, SD, VDD, GND). Lubang suara ada di **balik** papan, di bawah chip. Beli dari toko yang sama supaya ukurannya kembar. |
| 3 | Modul microSD mini 3,3 V | 1 | Rp8.000 | `micro sd card module mini 3.3v`, `tf card module spi mini` | Versi kecil **tanpa regulator** dan tanpa level shifter. Modul besar biru (5 V, ada AMS1117) terlalu besar dan boros. |
| 4 | Kartu microSD 32 GB | 1 | Rp55.000 | `micro sd 32gb class 10` | 32 GB = ±140 jam audio stereo. Merek jelas, kelas 10 atau A1. Diformat FAT32. |
| 5 | TP4056 Type-C dengan proteksi | 1 | Rp6.500 | `tp4056 type c protection` | Versi 6 pin dengan chip DW01. USB-C miliknya tidak dipakai: pengisian lewat USB-C ESP32. |
| 6 | LiPo 603040 600 mAh | 1 | Rp45.000 | `lipo 603040`, `baterai 603040 600mah` | 6 × 30 × 40 mm, **harus ada PCM** (papan proteksi kecil di ujung kabel). |
| 7 | Dioda Schottky SS14 atau 1N5819 | 1 | Rp1.000 | `ss14`, `1n5819` | Mencegah USB mengisi balik ke jalur baterai. |
| 8 | Resistor 100 kΩ ×2, 1 kΩ ×1 | 1 set | Rp1.000 | | Pembagi tegangan baterai dan resistor LED. |
| 9 | LED merah 3 mm diffuse | 1 | Rp500 | `led 3mm merah diffuse` | Diffuse (susu) supaya terlihat dari samping. |
| 10 | Tactile 6×6×5 mm + sakelar geser SS12D00 | 1 set | Rp3.500 | `tactile 6x6x5`, `ss12d00` | |
| 11 | Kabel silikon 30 AWG | 2 m | Rp8.000 | `kabel silikon 30awg` | 3 warna. |
| 12 | Double tape busa tipis + kapton | 1 | Rp5.000 | `double tape busa 0.5mm`, `kapton tape` | Busa juga menjadi gasket mikrofon. |
| 13 | Sekrup M2×10 tapping | 4 | Rp3.000 | `sekrup m2x10 tapping` | |
| 14 | Cetak casing PETG (jasa) | 1 | Rp25.000 | `jasa 3d print petg` | ±18 g. Kirim empat STL di [`hardware/stl`](../hardware/stl). |
| | **Total** | | **Rp330.500** | | |

### Opsional

| Komponen | Perkiraan | Untuk |
|---|---:|---|
| Modul RTC PCF8563 | Rp20.000 | Jam tetap benar walau sakelar dimatikan. Firmware mengenalinya otomatis di I2C 0x51 (SDA GPIO8, SCL GPIO9). Ruangnya di casing belum disediakan; tempel di sela kiri bawah. |
| Stiker pelat besi tipis | Rp10.000 | Menempel di HP atau case MagSafe. Tempel di tutup belakang. |

## Alat

- Solder mata kecil, timah 0,6–0,8 mm, flux
- Multimeter (wajib: cek polaritas baterai dan tegangan sebelum menyambung ESP32)
- Jangka sorong untuk mengukur modul sebelum mencetak casing
- Kabel USB-C **data**
- Pembaca kartu microSD (hanya untuk format pertama kali; setelah itu lewat USB SIMAK)

## Tips belanja

- **Satu toko untuk ESP32-S3, INMP441, modul microSD, TP4056.** Toko komponen besar biasanya punya keempatnya.
- **Mikrofon:** minta foto bagian belakang modul. Harus ada lubang kecil di bawah posisi chip.
- **Modul microSD:** cari foto dengan 6 pin (3V3/VCC, CS, MOSI, CLK/SCK, MISO, GND) dan ukuran sekitar 18 × 21 mm. Kalau penjual tidak tahu ukurannya, ukur setelah datang lalu ubah `sd` di `simak.scad`.
