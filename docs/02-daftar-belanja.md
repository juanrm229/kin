# 02 · Daftar belanja

Harga adalah perkiraan toko daring Indonesia (Tokopedia, Shopee, toko komponen) pada Desember 2026, belum termasuk ongkir. Versi CSV ada di [`hardware/bom/bom.csv`](../hardware/bom/bom.csv).

**Total ±Rp312.500**, atau ±Rp350.000 dengan ongkir dari 2–3 toko.

## Komponen

| # | Komponen | Jml | Perkiraan | Kata kunci pencarian | Catatan |
|---|---|---:|---:|---|---|
| 1 | ESP32-C3 SuperMini | 1 | Rp32.000 | `esp32 c3 supermini` | Pilih yang USB-C dan 4 MB flash. Ada versi dengan header terpasang. Pilih yang **belum disolder**. |
| 2 | E-paper 1,54 in 200×200 SPI | 1 | Rp110.000 | `weact epaper 1.54`, `e-paper 1.54 200x200 ssd1681` | Harus controller **SSD1681** (WeAct, Waveshare V2, GDEY0154D67). Hindari versi lama IL3829/GDEP015OC1 dan versi tiga warna (merah/kuning), karena refresh-nya 15 detik. |
| 3 | GY-291 ADXL345 | 1 | Rp22.000 | `gy-291 adxl345` | Sensor gerak dan ketukan. |
| 4 | Modul RTC PCF8563 | 1 | Rp15.000 | `pcf8563 module`, `rtc pcf8563` | Ambil yang kecil (±22 × 12 mm). Kalau ada dudukan baterai koin, boleh dilepas karena KIN menyuplai dari LiPo. |
| 5 | TP4056 Type-C dengan proteksi | 1 | Rp6.000 | `tp4056 type c protection` | Versi 6 pin (IN+, IN−, B+, B−, OUT+, OUT−) dengan chip DW01. |
| 6 | LiPo 503035 500 mAh | 1 | Rp28.000 | `lipo 503035 500mah` | Ukuran 5 × 30 × 35 mm, **harus ada PCM** (papan proteksi kecil di ujung). Kabel 2 pin. |
| 7 | MCP1700-3302E (TO-92) | 1 | Rp6.000 | `mcp1700 3.3v`, `mcp1700-3302e` | Regulator hemat, arus diam 1,6 µA. **Jangan** ganti dengan AMS1117 yang boros. Alternatif: HT7333. |
| 8 | Kapasitor, resistor, dioda | 1 set | Rp5.000 | lihat rincian | 220 µF 6,3 V (elko atau tantalum kecil) ×1, 1 µF keramik ×2, 100 nF ×2, 1 MΩ ×2, 100 kΩ ×3, 4,7 kΩ SMD 0603/0805 ×1, dioda Schottky SS14 atau 1N5819 ×1 |
| 9 | Tactile 6×6×5 mm + sakelar geser | 1 set | Rp4.500 | `tactile switch 6x6x5`, `slide switch ss12d00` | 3 tactile (tinggi total 5 mm) dan 1 sakelar geser mini SS12D00 atau MSK-12C02. |
| 10 | PCB lubang 5×7 cm | 1 | Rp4.000 | `pcb lubang 5x7 double side` | Dipotong 2 bagian: papan tombol (±40 × 9 mm) dan papan regulator (±14 × 9 mm). |
| 11 | Kabel silikon 30 AWG | 2 m | Rp8.000 | `kabel silikon 30awg` | Atau kabel wrapping. Beli 2–3 warna. |
| 12 | Sekrup M2×6 tapping | 3 | Rp3.000 | `sekrup m2x6 tapping` | Kepala bulat atau flat. |
| 13 | Tali gantungan | 1 | Rp6.000 | `tali lanyard pendek` | Tali harus muat lubang Ø3,6 mm. |
| 14 | Cetak casing (jasa) | 1 | Rp55.000 | `jasa 3d print petg` | ±25 g PETG. Kirim keempat file STL. Kalau punya printer sendiri, biayanya ±Rp6.000. |
| 15 | Kapton, double tape, busa | 1 | Rp8.000 | `kapton tape`, `double tape busa tipis` | Isolasi modul dan bantalan baterai. |

## Alat (tidak dihitung)

- Solder dengan mata kecil, timah 0,6–0,8 mm, flux
- Multimeter (wajib untuk mengecek tegangan sebelum menyambung baterai)
- Pinset, tang potong kecil, cutter
- Solder uap atau solder biasa dengan mata pisau kecil untuk melepas resistor SMD
- Kabel USB-C **data** (bukan kabel isi daya saja)

## Tips belanja

- **Satu toko untuk modul.** ESP32-C3, ADXL345, PCF8563, dan TP4056 sering ada di toko yang sama, jadi ongkirnya cuma sekali.
- **E-paper adalah komponen termahal.** Periksa foto belakang modul. Tulisan `SSD1681` atau `GDEY0154D67` adalah yang dicari. Kalau penjual tidak tahu, minta foto label kabel fleksibel.
- **Baterai.** Hindari baterai tanpa merek dengan kapasitas tidak masuk akal (misalnya 503035 "1200 mAh"). Ukuran 503035 yang jujur adalah 450–550 mAh.
- **Lebih murah lagi?** Tanpa RTC (−Rp15.000), jam ditahan oleh RTC internal ESP32 yang meleset beberapa menit sehari. Firmware tetap jalan, tapi pilihan ini tidak didukung resmi.

## Kenapa komponen ini

| Pilihan | Alasan |
|---|---|
| ESP32-C3 alih-alih ESP32 biasa | Lebih kecil, deep sleep ±5 µA, USB native (tidak perlu chip USB-serial), dan bisa ESP-NOW untuk Soul Link. |
| E-paper alih-alih OLED | Gambar tetap tampil tanpa daya, dan terbaca di bawah matahari. OLED yang selalu menyala akan menghabiskan baterai dalam satu sampai dua hari. |
| PCF8563 alih-alih DS3231 | Arus ±0,25 µA dan modulnya kecil. DS3231 lebih akurat tapi modul umumnya besar dan memakai LED. |
| MCP1700 alih-alih LDO bawaan papan | LDO bawaan SuperMini memboroskan puluhan µA dan perlu 5 V. MCP1700 mengambil langsung dari baterai. |

Lanjut ke [03 · Perakitan](03-perakitan.md).
