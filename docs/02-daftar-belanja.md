# 02 · Daftar belanja

Harga komponen utama dicek langsung di Tokopedia pada **2 Desember 2026**, belum termasuk ongkir. Komponen kecil masih perkiraan. Versi CSV ada di [`hardware/bom/bom.csv`](../hardware/bom/bom.csv).

**Total ±Rp345.000**, atau ±Rp370.000 dengan ongkir dari 3–4 toko (banyak listing menawarkan gratis ongkir, tergantung alamat dan promo).

Harga dan stok di toko daring cepat berubah. Kalau link di bawah sudah habis, pakai kata kunci pencarian di tabel komponen.

## Komponen

| # | Komponen | Jml | Perkiraan | Kata kunci pencarian | Catatan |
|---|---|---:|---:|---|---|
| 1 | ESP32-C3 SuperMini | 1 | Rp21.000 | `esp32 c3 supermini` | Pilih yang USB-C dan 4 MB flash. Ada versi dengan header terpasang. Pilih yang **belum disolder**. |
| 2 | E-paper 1,54 in 200×200 SPI | 1 | Rp121.000 | `weact epaper 1.54`, `e-paper 1.54 200x200 ssd1681` | Harus controller **SSD1681** (WeAct, Waveshare V2, GDEY0154D67). Hindari versi lama IL3829/GDEP015OC1 dan versi tiga warna (merah/kuning), karena refresh-nya 15 detik. |
| 3 | GY-291 ADXL345 | 1 | Rp24.500 | `gy-291 adxl345` | Sensor gerak dan ketukan. |
| 4 | Modul RTC PCF8563 | 1 | Rp19.700 | `pcf8563 module`, `rtc pcf8563` | Untuk S1 ambil yang kecil (±22 × 12 mm). KIN Kartu muat papan panjang sampai 43 × 18 mm. Kalau ada dudukan baterai koin, boleh dilepas karena KIN menyuplai dari LiPo. |
| 5 | TP4056 Type-C dengan proteksi | 1 | Rp6.500 | `tp4056 type c protection` | Versi 6 pin (IN+, IN−, B+, B−, OUT+, OUT−) dengan chip DW01. |
| 6 | LiPo 503035 500 mAh | 1 | Rp64.000 | `lipo 503035 500mah` | Ukuran 5 × 30 × 35 mm, **harus ada PCM** (papan proteksi kecil di ujung). Kabel 2 pin. |
| 7 | MCP1700-3302E (TO-92) | 1 | Rp19.900 | `mcp1700 3.3v`, `mcp1700-3302e` | Regulator hemat, arus diam 1,6 µA. **Jangan** ganti dengan AMS1117 yang boros. Alternatif lebih murah: HT7333, tapi urutan kaki versi TO-92 berbeda antar pabrik, jadi cek dengan multimeter. |
| 8 | Kapasitor, resistor, dioda | 1 set | Rp5.000 | lihat rincian | 220 µF 6,3 V (elko atau tantalum kecil) ×1, 1 µF keramik ×2, 100 nF ×2, 1 MΩ ×2, 100 kΩ ×3, 4,7 kΩ SMD 0603/0805 ×1, dioda Schottky SS14 atau 1N5819 ×1 |
| 9 | Tactile 6×6×5 mm + sakelar geser | 1 set | Rp4.500 | `tactile switch 6x6x5`, `slide switch ss12d00` | 3 tactile (tinggi total 5 mm) dan 1 sakelar geser mini SS12D00 atau MSK-12C02. |
| 10 | PCB lubang 5×7 cm | 1 | Rp4.000 | `pcb lubang 5x7 double side` | Dipotong 2 bagian: papan tombol (±40 × 9 mm) dan papan regulator (±14 × 9 mm). |
| 11 | Kabel silikon 30 AWG | 2 m | Rp8.000 | `kabel silikon 30awg` | Atau kabel wrapping. Beli 2–3 warna. |
| 12 | Sekrup M2×6 tapping | 3 | Rp3.000 | `sekrup m2x6 tapping` | Kepala bulat atau flat. |
| 13 | Tali gantungan | 1 | Rp6.000 | `tali lanyard pendek` | Tali harus muat lubang Ø3,6 mm. |
| 14 | Cetak casing (jasa) | 1 | Rp30.000 | `jasa 3d print petg` | ±25 g PETG. Jasa di Tokopedia Rp400–1.200 per gram tergantung tinggi layer, sebagian minimal 25 g. Minta layer 0,2 mm dan kirim keempat file STL. Kalau punya printer sendiri, biayanya ±Rp6.000. |
| 15 | Kapton, double tape, busa | 1 | Rp8.000 | `kapton tape`, `double tape busa tipis` | Isolasi modul dan bantalan baterai. |

**Total: Rp345.100**

## Toko yang sudah dicek (2 Desember 2026)

| Komponen | Toko | Kota | Harga | Catatan |
|---|---|---|---:|---|
| E-paper WeAct 1,54" SSD1681 | [Syalis Electrical Store](https://www.tokopedia.com/syalis-electrical/weact-studio-1-54-inch-black-white-epaper-module-epaper-display-driver-ic-ssd1681-syalis-1731140617723020668) | Bandung | Rp121.000 | Stok sedikit, jadi **beli ini duluan**. Cadangan: [WeAct di AliExpress](https://www.aliexpress.com/i/3256806104827483.html), 2–3 minggu. |
| ESP32-C3 SuperMini | [Fortuna Jogja](https://www.tokopedia.com/fortunajogja/esp32-c3-super-mini-wifi-wireless-bluetooth-esp32-c3-1733062510743684192) | Yogyakarta | Rp21.000 | Harga diskon. Bukan varian "Expansion Board". |
| GY-291 ADXL345 | [Fortuna Jogja](https://www.tokopedia.com/fortunajogja/adxl345-gy-291-digital-3-axis-accelerometer-of-gravity-adxl-345) | Yogyakarta | Rp24.500 | |
| RTC PCF8563 | [Fortuna Jogja](https://www.tokopedia.com/fortunajogja/modul-rtc-pcf8563-i2c-protocol-cmos-real-time-clock-board) | Yogyakarta | Rp19.700 | |
| TP4056 Type-C + proteksi | [ApikTronik](https://www.tokopedia.com/apiktronik/modul-tp4056-usb-type-c-1a-5v-dengan-proteksi) | Banyumas | Rp6.500 | Fortuna Jogja juga punya (Rp3.800), tapi minimal beli 10. |
| LiPo 503035 500 mAh | [i-Component](https://www.tokopedia.com/i-component/original-baterai-3-7v-500mah-lithium-polymer-battery-503035) | Bekasi | Rp64.000 | Alternatif Rp20.000: [baterai pengganti Xoss G+](https://www.tokopedia.com/globalprimasukses/baterai-xoss-g-503035-3-7v-500mah), tapi listing tidak menyebut PCM dan toko tidak menerima retur. Tanyakan dulu ke penjual. |
| MCP1700-3302E | [ELEKTERONG2](https://www.tokopedia.com/elekterong/mcp1700-3302e-to-92-mcp1700-3302e-mcp1700-3302e-mantaaafff) | | Rp19.900 | |

Tiga modul dari Fortuna Jogja bisa dibeli sekaligus supaya ongkirnya cuma sekali. Komponen kecil (tactile, sakelar, dioda, resistor, kapasitor, PCB lubang, kabel) ada di hampir semua toko elektronik. Usahakan ambil di toko yang sama dengan modul.

**Shopee** tidak bisa dicek otomatis. Untuk membandingkan, cari dengan kata kunci di tabel komponen, misalnya [`weact epaper 1.54`](https://shopee.co.id/search?keyword=weact%20epaper%201.54).

**Hindari** listing e-paper 1,54" seharga Rp370 ribu ke atas. Kebanyakan versi tiga warna, NFC, Spectra 6, atau papan ESP32-S3 lengkap, dan tidak cocok untuk firmware KIN.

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
- **Lebih murah lagi?** Tanpa RTC (−Rp19.700), jam ditahan oleh RTC internal ESP32 yang meleset beberapa menit sehari. Firmware tetap jalan, tapi pilihan ini tidak didukung resmi.

## Kenapa komponen ini

| Pilihan | Alasan |
|---|---|
| ESP32-C3 alih-alih ESP32 biasa | Lebih kecil, deep sleep ±5 µA, USB native (tidak perlu chip USB-serial), dan bisa ESP-NOW untuk Soul Link. |
| E-paper alih-alih OLED | Gambar tetap tampil tanpa daya, dan terbaca di bawah matahari. OLED yang selalu menyala akan menghabiskan baterai dalam satu sampai dua hari. |
| PCF8563 alih-alih DS3231 | Arus ±0,25 µA dan modulnya kecil. DS3231 lebih akurat tapi modul umumnya besar dan memakai LED. |
| MCP1700 alih-alih LDO bawaan papan | LDO bawaan SuperMini memboroskan puluhan µA dan perlu 5 V. MCP1700 mengambil langsung dari baterai. |

Lanjut ke [03 · Perakitan](03-perakitan.md).
