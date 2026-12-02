# 15 · Panduan rakit KIN Kartu, langkah demi langkah

Panduan ini menemani [13 · Edisi Kartu](13-edisi-kartu.md) dari belanja sampai KIN menyala di gantungan kuncimu. Setiap komponen, setiap modifikasi, dan setiap kabel ada gambarnya. Kabel diberi kode (D1, S5, L3, ...) yang sama di gambar, di tabel, dan di daftar periksa.

> **Status:** KIN Kartu belum pernah dirakit. Posisi modul diambil dari model casing, panjang kabel dihitung dari posisi itu, dan urutan pin mengikuti modul yang paling umum. Modul dari penjualmu bisa sedikit berbeda, jadi **tulisan di papanmu selalu menang atas gambar di sini.** Kalau menemukan yang tidak cocok, tulis di Laporan rakit supaya panduan ini bisa diperbaiki.

| | |
|---|---|
| Waktu | ±6–8 jam, sebaiknya dibagi 3 sesi (siapkan modul · solder · rakit) |
| Tingkat | menengah: menyolder kabel 30 AWG ke lubang pin, satu resistor SMD |
| Modal | ±Rp292 ribu tanpa ongkir, belum termasuk alat ([daftar belanja](13-edisi-kartu.md#daftar-belanja)) |
| Hasil | kartu 98 × 66 × 12 mm, slot 3 kartu (atau pelacak + 1 kartu), lubang ring kunci, ±1–1,5 bulan per isi daya |

## Isi

1. [Gambaran besar](#1-gambaran-besar)
2. [Belanja dan cek barang datang](#2-belanja-dan-cek-barang-datang)
3. [Alat](#3-alat)
4. [Cetak casing](#4-cetak-casing)
5. [Siapkan modul](#5-siapkan-modul)
6. [Flash dan uji ESP32 sendirian](#6-flash-dan-uji-esp32-sendirian)
7. [Teknik menyolder](#7-teknik-menyolder)
8. [Tata letak, templat kertas, dan potong kabel](#8-tata-letak-templat-kertas-dan-potong-kabel)
9. [Solder kelompok 1: daya](#9-solder-kelompok-1-daya)
10. [Solder kelompok 2: sensor, jam, tombol](#10-solder-kelompok-2-sensor-jam-tombol)
11. [Solder kelompok 3: layar](#11-solder-kelompok-3-layar)
12. [Masukkan ke baki](#12-masukkan-ke-baki)
13. [Tutup, kartu, dan ring](#13-tutup-kartu-dan-ring)
14. [Nyalakan dan isi di Meja KIN](#14-nyalakan-dan-isi-di-meja-kin)
15. [Kalau ada masalah](#15-kalau-ada-masalah)
16. [Daftar periksa akhir](#16-daftar-periksa-akhir)

## 1. Gambaran besar

| Depan | Belakang |
|---|---|
| ![KIN Kartu dari depan](gambar/kartu-depan.png) | ![KIN Kartu dari belakang](gambar/kartu-belakang.png) |

KIN Kartu terdiri dari tiga lapis: **baki depan** (jendela layar, tombol, dan semua modul berjajar dalam kedalaman 6,2 mm), **tutup baki** 0,8 mm, dan **slot kartu** di paling belakang. Dua sekrup M2 di ujung kiri (dilihat dari belakang) mengikat ketiganya, dua pasak mengunci ujung lainnya.

![Gambar urai KIN Kartu](gambar/kartu-urai.png)

Urutan kerjanya:

1. **Belanja**, lalu cek setiap barang saat datang.
2. **Cetak** kupon uji, lalu lima bagian casing.
3. **Siapkan modul**: lepas header, LED, dudukan baterai koin, dan ganti satu resistor.
4. **Flash ESP32** sebelum menyolder apa pun, supaya tahu papannya sehat.
5. **Solder di atas templat kertas**, di luar casing, dalam tiga kelompok. Setelah tiap kelompok ada uji kecil.
6. **Pindahkan ke baki** sebagai satu kesatuan, tutup, sekrup.
7. **Isi Meja KIN**: jam, nama, WhatsApp, QRIS, kota.

Kenapa disolder di luar casing? Baki PETG bisa meleleh kena ujung solder, dan ruang 6,2 mm terlalu sempit untuk tangan dan solder. Kabel silikon cukup lentur untuk dipindahkan setelah semuanya tersambung.

> **Arah pandang.** Semua gambar tata letak dan kabel **dilihat dari belakang dengan tutup dibuka**, karena begitulah kamu bekerja. Dari arah ini layar ada di **kanan**, sekrup dan lubang ring di **kiri**, dan urutan tombol dari kiri ke kanan adalah **C, B, A**. Dari depan nanti urutannya A, B, C.

## 2. Belanja dan cek barang datang

Daftar lengkap dengan link toko dan harga ada di [13 · Edisi Kartu, Daftar belanja](13-edisi-kartu.md#daftar-belanja). CSV-nya: [`hardware/bom/bom-kartu.csv`](../hardware/bom/bom-kartu.csv).

![Semua komponen KIN Kartu](gambar/rakit-kartu/komponen.svg)

**Urutan beli:** e-paper dulu (stoknya paling sedikit), lalu tiga modul dari Fortuna Jogja sekaligus (ESP32-C3, ADXL345, PCF8563), lalu sisanya. Sambil menunggu kiriman, cetak casing.

**Cek saat barang datang.** Lebih baik retur sekarang daripada menemukan masalah setelah menyolder.

| No | Barang | Yang dicek |
|---:|---|---|
| 1 | ESP32-C3 SuperMini | Tulisan **C3** di chip, colokan USB-C, 16 lubang pin. Bukan varian "Expansion Board". Colok ke komputer: harus muncul port baru |
| 2 | E-paper WeAct 1,54" | Kaca utuh tanpa retak di sudut, pita FPC tidak terlipat. Tulisan **SSD1681** atau "V2" di listing atau papan. Ukur papan: ±33 × 48 mm |
| 3 | GY-291 ADXL345 | 8 lubang pin berderet: GND, VCC, CS, INT1, INT2, SDO, SDA, SCL |
| 4 | PCF8563 | Ada tulisan SDA, SCL, VCC, GND. Kristal (silinder perak kecil) tidak penyok. Ukur papan: **≤43 × 18 mm** |
| 5 | TP4056 | Ada **6 pad** (IN+, IN−, B+, B−, OUT+, OUT−) dan chip kecil DW01 + 8205A. Yang 4 pad tidak punya proteksi: jangan dipakai. Ukur: ≤29 × 17,5 mm termasuk USB-C |
| 6 | LiPo 502030 | Ukur: tebal ≤5,2 mm, panjang termasuk PCM ≤32 mm. Ada papan kecil (PCM) di ujung kabel, terbungkus selotip kuning. Tidak menggembung |
| 7 | MCP1700-3302E | Tulisan **1700** dan **3302** di badan. Bukan 1700-1802 (1,8 V) |
| 8 | Komponen kecil | Elko 220 µF **diameter ≤5 mm**, 2 × 1 µF, 100 nF, 2 × 1 MΩ, 3 × 100 kΩ (1/4 W, badan ≤2,5 mm), 1 × 10 kΩ SMD (0603 atau 0805, tanda 103 atau 01C), SS14 |
| 9 | Tactile | Ukur tinggi total: **4,3 mm**. Yang 5 mm membuat tombol mengganjal |
| 10 | SS12D00**G3** | 3 kaki, tuas **3 mm**, bergeser lancar |

> **Kapasitor 220 µF.** Elko 6,3 V biasa sering berdiameter 6,3 mm, terlalu tebal untuk baki 6,2 mm bila direbahkan. Pilih diameter 5 mm (ukuran 5 × 7 mm), atau ganti dengan tantalum SMD 220 µF 6,3 V, atau keramik 100 µF 6,3 V ukuran 1206. Ketiganya cukup untuk menahan lonjakan arus saat layar refresh.

## 3. Alat

![Alat yang dibutuhkan](gambar/rakit-kartu/alat.svg)

Tambahan yang membantu: jangka sorong (untuk mengukur modul dan USB-C), selotip kertas untuk label kabel, dan printer kertas untuk templat 1:1.

## 4. Cetak casing

Mulai dari **kupon uji** (`kin_kartu_coupon.stl`, ±15 menit): satu soket tombol, satu boss sekrup, satu lubang pasak, dan potongan dinding dengan lubang USB-C. Cek empat hal:

- [ ] Tactile 6×6×4,3 duduk rata di soket, dan tutup tombol (cetak 1 dari `kin_kartu_buttons.stl`) bergerak bebas.
- [ ] Tombol **belum tertekan** sebelum tutup tombol didorong: tekan dari depan, harus masih terasa klik.
- [ ] Sekrup M2×8 menggigit di boss tanpa membuatnya retak.
- [ ] Colokan USB-C kabelmu masuk ke lubang tanpa dipaksa.

Kalau ada yang meleset, ubah angkanya di bagian atas [`hardware/case/kin_kartu.scad`](../hardware/case/kin_kartu.scad) lalu render ulang (lihat [06 · Casing](06-casing.md)).

| File | Orientasi cetak | Waktu (perkiraan) |
|---|---|---|
| `kin_kartu_coupon.stl` | rata di bed | 15 menit |
| `kin_kartu_front.stl` | **muka depan menghadap bed** (sudah begitu di file) | 1,5–2 jam |
| `kin_kartu_cover.stl` | rata di bed, **tiga bantalan tombol ke atas** (sudah begitu di file) | 20 menit |
| `kin_kartu_sleeve.stl` | **sisi belakang menghadap bed**, pasak ke atas (sudah begitu di file) | 1 jam |
| `kin_kartu_buttons.stl` | flens menghadap bed | 10 menit |

| Setelan | Nilai |
|---|---|
| Bahan | **PETG** (PLA bisa melengkung di saku atau mobil yang panas) |
| Tinggi layer | 0,2 mm, kecuali tutup tombol 0,12 mm |
| Dinding | 3 garis |
| Atas/bawah | 5 layer (tutup baki 0,8 mm otomatis padat) |
| Infill | 25% gyroid |
| Support | tidak perlu |
| Brim | 3 mm untuk baki depan kalau bed kurang lengket |

Kalau memakai jasa cetak, kirim kelima file dan tulis di catatan: "PETG, layer 0,2, tanpa support, orientasi sesuai file".

![Langkah 1: baki kosong](gambar/rakit-kartu/langkah-1.png)

Setelah dicetak, cek baki: jendela layar bersih tanpa benang plastik, tiga lubang tombol tembus, dua boss sekrup, dua lubang pasak, dan cincin lubang ring utuh, celah sakelar di dinding kiri (dilihat dari belakang) dan lubang USB-C di dinding atas terbuka. Bersihkan sisa plastik dengan cutter.

## 5. Siapkan modul

Semua modifikasi dikerjakan **sebelum** ada kabel yang disolder. Satu lembar gambar untuk tiap modul.

### 5.1 ESP32-C3 SuperMini

![ESP32-C3 SuperMini](gambar/rakit-kartu/esp32.svg)

- Jangan pasang header yang ikut di bungkus.
- Lepas LED merah daya. LED biru boleh dibiarkan.
- Tempel selotip kertas kecil bertuliskan nomor GPIO di dekat tiap lubang yang dipakai. Ini mengurangi salah solder lebih dari apa pun.

### 5.2 E-paper

![E-paper WeAct 1,54 inci](gambar/rakit-kartu/epaper.svg)

Melepas header 8 pin paling mudah begini: potong plastik hitamnya dengan tang potong sehingga tiap pin berdiri sendiri, lalu panaskan dan cabut pin satu per satu dengan pinset. Bersihkan lubang dengan solder wick. **Jangan menekan kaca** saat memegang papan: letakkan kaca menghadap ke bawah di atas kain bersih.

### 5.3 TP4056

![TP4056 Type-C dengan proteksi](gambar/rakit-kartu/tp4056.svg)

Mengganti R_PROG adalah satu-satunya pekerjaan SMD. Caranya: beri sedikit timah baru di kedua ujung resistor lama, panaskan kedua ujung bergantian dengan cepat sambil didorong pinset sampai lepas. Bersihkan pad, beri timah tipis di satu pad, letakkan resistor 10 kΩ dengan pinset, panaskan pad itu, lalu solder ujung lainnya. Kalau ragu, tukang servis HP bisa mengerjakannya dalam beberapa menit.

Arus isi = 1200 / R_PROG. Dengan 10 kΩ: ±120 mA, setengah kapasitas baterai per jam (0,5 C). Isi penuh ±2,5 jam.

### 5.4 PCF8563

![Modul RTC PCF8563](gambar/rakit-kartu/pcf8563.svg)

Dudukan baterai koin dilepas dengan memanaskan dua kakinya bergantian sambil diungkit. Kalau ada baterai koin di dalamnya, keluarkan dulu.

Modul dari Fortuna Jogja berupa papan panjang ±43 × 18 mm. **Papan tidak perlu dipotong**: kotaknya di baki sudah dibuat untuk ukuran ini, memanjang di tengah baki. Ujung pin menghadap ESP32.

### 5.5 ADXL345

![GY-291 ADXL345](gambar/rakit-kartu/adxl345.svg)

Buat dua jumper pendek di modul ini sebelum dipasang: **CS ke VCC** (supaya modul bicara I2C) dan **SDO ke GND** (alamat 0x53). Pakai potongan kaki resistor, solder di sisi bawah supaya rata.

### 5.6 Tombol

![Tombol tactile](gambar/rakit-kartu/tombol.svg)

Siapkan ketiga tombol sekaligus: cek kaki dengan multimeter, potong kaki b dan c, tekuk kaki a dan d rata ke samping, beri timah. Solder resistor 100 kΩ ke kaki a (sinyal), lalu tekuk sehingga badannya **rebah** di lantai baki, di celah antara soket tombol itu dan soket berikutnya (lihat tata letak). Tengah punggung tombol dibiarkan bebas: di situ bantalan tutup baki menahan tombol. Kabel ke GPIO dan GND disolder nanti di langkah 10.

### 5.7 Komponen kecil

![Jalur daya dan komponen kecil](gambar/rakit-kartu/daya.svg)

Kenali arah tiap komponen sebelum menyolder. SS14 dan elko punya kutub: terbalik berarti KIN tidak mengisi daya (SS14) atau kapasitornya rusak (elko).

**MCP1700 dirakit gantung** di zona Z1, tanpa PCB: potong ketiga kakinya sampai ±4 mm, solder kapasitor 1 µF langsung dari kaki VIN ke kaki GND dan satu lagi dari VOUT ke GND, lalu bungkus dengan kapton. **Pembagi tegangan** (zona Z3): solder dua resistor 1 MΩ berurutan, kaki tengahnya juga mendapat kapasitor 100 nF ke ujung bawah. Bungkus kapton juga.

## 6. Flash dan uji ESP32 sendirian

Sebelum menyolder apa pun ke ESP32, pastikan papannya sehat.

```powershell
cd firmware
python -m platformio run -e kin-kartu -t upload
python -m platformio device monitor
```

Kalau port tidak terdeteksi: tahan BOOT, colok USB, lepas BOOT, lalu ulangi upload.

Tanpa layar terpasang, firmware menunggu layar yang tidak menjawab (batas tunggu pustaka GxEPD2 ±10 detik per gambar). Jadi tunggu sampai ±30 detik setelah upload sebelum mengetik perintah.

- [ ] Upload selesai tanpa error.
- [ ] Ketik `INFO` di monitor. Ada `"edition":"kartu"`. `"rtc":false` dan `"acc":false` masih wajar karena belum ada modul.
- [ ] Ketik `SELFTEST`. Hasilnya `SELFTEST 1880201507 OK`.

## 7. Teknik menyolder

![Teknik menyolder kabel 30 AWG](gambar/rakit-kartu/solder.svg)

Latih lima sambungan di potongan PCB lubang atau di header bekas sebelum mulai. Kabel 30 AWG sangat tipis: begitu timahnya menyatu, angkat solder dan jangan gerakkan kabel sampai timah membeku.

## 8. Tata letak, templat kertas, dan potong kabel

![Tata letak di baki](gambar/rakit-kartu/tata-letak.svg)

**Buat templat 1:1.** Cetak gambar tata letak di atas di kertas A4, lalu atur skalanya sampai garis "98 mm" benar-benar 98 mm saat diukur. Tempel templat di meja kerja. Letakkan setiap modul di kotaknya dengan sisi yang sama menghadap ke atas seperti nanti di baki: komponen ESP32, TP4056, PCF8563, dan ADXL345 menghadap ke atas, e-paper kacanya menghadap ke bawah, tombol kakinya ke atas.

**Zona kuning** adalah tempat komponen kecil:

| Zona | Isi | Catatan |
|---|---|---|
| Z1 | MCP1700 + 2 × 1 µF | di kiri ujung PCF8563 (dilihat dari belakang), direbahkan |
| Z2 | elko 220 µF | direbahkan sejajar dinding, antara cincin lubang ring dan sekrup bawah |
| Z3 | 1 MΩ + 1 MΩ + 100 nF | di atas Z1, dua resistor berdampingan dan disambung di ujung bawah |
| Z4 | SS14 | di antara sakelar dan sekrup atas |

**Potong semua kabel dulu.** Panjang di tabel sudah termasuk 12 mm untuk kupasan dan kelonggaran. Tempel bendera selotip kecil bertuliskan kodenya di tengah tiap kabel. Warna di gambar hanya pembeda: kalau kabelmu satu warna, label inilah yang menjaga urutan. Usahakan paling tidak **merah untuk 3V3 dan hitam untuk GND**.

| Kabel | Dari | Ke | Warna di gambar | Panjang |
|---|---|---|---|---:|
| D1 | ESP32 5V | SS14 anoda (sisi tanpa garis) | oranye | 60 mm |
| D2 | SS14 katoda (sisi bergaris) | TP4056 IN+ | oranye | 100 mm |
| D3 | TP4056 OUT+ | sakelar, kaki tengah | ungu | 65 mm |
| D4 | sakelar, kaki pinggir | pembagi, ujung atas | ungu | 25 mm |
| D5 | sakelar, kaki pinggir yang sama | MCP1700 VIN | ungu | 35 mm |
| D6 | MCP1700 VOUT | ESP32 3V3 | merah | 70 mm |
| D7 | ESP32 GND | TP4056 OUT− | hitam | 80 mm |
| D8 | TP4056 OUT− | MCP1700 GND | hitam | 60 mm |
| D9 | pembagi, titik tengah | ESP32 GPIO0 | merah muda | 55 mm |
| D10 | MCP1700 VOUT | elko + | merah | 25 mm |
| D11 | MCP1700 GND | elko − | hitam | 25 mm |
| D12 | pembagi, ujung bawah | elko − | hitam | 35 mm |
| S1 | MCP1700 VOUT | PCF8563 VCC | merah | 65 mm |
| S2 | MCP1700 GND | PCF8563 GND | hitam | 65 mm |
| S3 | PCF8563 VCC | ADXL345 VCC | merah | 80 mm |
| S4 | PCF8563 GND | ADXL345 GND | hitam | 80 mm |
| S5 | ESP32 GPIO8 | PCF8563 SDA | kuning | 35 mm |
| S6 | PCF8563 SDA | ADXL345 SDA | kuning | 60 mm |
| S7 | ESP32 GPIO9 | PCF8563 SCL | hijau | 35 mm |
| S8 | PCF8563 SCL | ADXL345 SCL | hijau | 55 mm |
| S9 | ESP32 GPIO5 | ADXL345 INT1 | toska | 100 mm |
| T1 | ESP32 GPIO2 | tombol A, kaki sinyal | abu-abu | 95 mm |
| T2 | ESP32 GPIO3 | tombol B, kaki sinyal | abu-abu | 85 mm |
| T3 | ESP32 GPIO4 | tombol C, kaki sinyal | abu-abu | 75 mm |
| T4 | TP4056 OUT− | tombol C, kaki GND | hitam | 55 mm |
| T5 | tombol C, kaki GND | tombol B, kaki GND | hitam | 25 mm |
| T6 | tombol B, kaki GND | tombol A, kaki GND | hitam | 25 mm |
| T7 | MCP1700 VOUT | pull-up tombol C, ujung atas | merah | 85 mm |
| T8 | pull-up tombol C | pull-up tombol B | merah | 25 mm |
| T9 | pull-up tombol B | pull-up tombol A | merah | 25 mm |
| L1 | ESP32 3V3 | e-paper VCC | merah | 80 mm |
| L2 | ESP32 GND | e-paper GND | hitam | 85 mm |
| L3 | ESP32 GPIO7 | e-paper SDA (DIN) | biru | 70 mm |
| L4 | ESP32 GPIO6 | e-paper SCL (CLK) | biru | 75 mm |
| L5 | ESP32 GPIO10 | e-paper CS | biru | 65 mm |
| L6 | ESP32 GPIO21 | e-paper DC | biru | 65 mm |
| L7 | ESP32 GPIO1 | e-paper RES | biru | 85 mm |
| L8 | ESP32 GPIO20 | e-paper BUSY | biru | 70 mm |

Total ±2,3 m. Daftar belanja menyebut 3 m supaya ada cadangan untuk salah potong.

**Kabel bawaan LiPo** (merah ke B+, hitam ke B−) dipotong sampai cukup mencapai pad TP4056, tetapi **jangan dipotong bersamaan**: potong satu, kupas, solder, baru potong yang lain. Kalau dua ujung terbuka saling sentuh, baterai terhubung singkat.

Peta pin dan alasannya ada di [04 · Pengawatan](04-pengawatan.md). Kartu memakai peta pin yang sama dengan S1, kecuali R_PROG dan tidak ada PCB tombol.

## 9. Solder kelompok 1: daya

![Kabel 1 dari 3: daya](gambar/rakit-kartu/kabel-1-daya.svg)

Urutan yang disarankan:

1. SS14 ke kabel D1 dan D2 (perhatikan garisnya), lalu D1 ke ESP32 5V dan D2 ke TP4056 IN+.
2. D3 dari TP4056 OUT+ ke kaki tengah sakelar.
3. MCP1700 rakitan gantung: D5 ke VIN, D6 dan D10 ke VOUT, D8 dan D11 ke GND.
4. Pembagi: D4 ke ujung atas, D9 ke titik tengah, D12 ke ujung bawah.
5. D7: ESP32 GND ke TP4056 OUT−.
6. Elko: D10 ke kaki +, D11 dan D12 ke kaki −.
7. **Baterai belum.**

**Ukur sebelum baterai disambung** (multimeter, mode tahanan, USB tidak dicolok):

- [ ] 3V3 ke GND: **bukan** 0 Ω. Nilainya naik pelan karena kapasitor terisi, itu wajar.
- [ ] D5 (VBAT_SW) ke GND: bukan 0 Ω.
- [ ] TP4056 B+ ke B−: bukan 0 Ω.
- [ ] TP4056 IN− ke OUT−: 0 Ω. Kalau tidak, tambahkan kabel pendek IN− ke OUT−.

**Colok USB, sakelar OFF, tanpa baterai** (multimeter, mode tegangan DC):

- [ ] ESP32 5V ke GND: ±5 V.
- [ ] TP4056 IN+ ke GND: ±4,6–4,8 V (turun sedikit setelah dioda).
- [ ] ESP32 3V3 ke GND: ±3,3 V (dari regulator bawaan papan).

**Sambungkan baterai.** Cabut USB. Solder kabel merah LiPo ke B+, lalu hitam ke B−. Sakelar ON:

- [ ] MCP1700 VOUT ke GND: 3,3 V.
- [ ] Colok USB, buka monitor, ketik `INFO`: `"bat"` antara 3500 dan 4200 (mV).

Kalau ada yang panas atau berbau, cabut USB dan matikan sakelar segera, lalu cek polaritas SS14, elko, dan B+/B−.

## 10. Solder kelompok 2: sensor, jam, tombol

![Kabel 2 dari 3: sensor, jam, dan tombol](gambar/rakit-kartu/kabel-2-sensor-tombol.svg)

1. PCF8563: S1 (VCC), S2 (GND), S5 (SDA), S7 (SCL).
2. ADXL345: S3, S4 dari PCF8563, S6 (SDA), S8 (SCL), S9 (INT1). Pastikan jumper CS–VCC dan SDO–GND dari langkah 5.5 sudah ada.
3. Tombol: rel GND (T4 → C → B → A), rel 3V3 di ujung bebas resistor pull-up (T7 → C → B → A), lalu kabel sinyal T1, T2, T3. **Cek ulang: A ke GPIO2, B ke GPIO3, C ke GPIO4.**

Uji:

- [ ] Sakelar ON, colok USB, `INFO`: `"rtc":true` dan `"acc":true`.
- [ ] Ketuk-ketuk ADXL345 dengan jari, lalu `INFO` lagi: tidak ada reset.
- [ ] Tekan A, B, C bergantian sambil melihat monitor serial: KIN bangun dan bereaksi.
- [ ] **Jangan tahan tombol A saat menyalakan**: GPIO2 adalah pin strapping.

## 11. Solder kelompok 3: layar

![Kabel 3 dari 3: layar](gambar/rakit-kartu/kabel-3-layar.svg)

Delapan kabel dari ESP32 ke baris pin e-paper: L1 (VCC), L2 (GND), lalu enam kabel sinyal. Kabel e-paper berjalan **di atas punggung papan e-paper**, bukan di celah sempit antara ESP32 dan rel. Rapikan berdampingan seperti pita, lalu tutup barisan sambungan dengan kapton.

Uji:

- [ ] Sakelar ON, colok USB, tekan B: layar menampilkan kamar KIN, atau pesan "Jamku berhenti" (wajar, jam belum disetel).
- [ ] Tidak ada garis atau bintik aneh di layar. Kalau layar tidak berubah sama sekali, cek BUSY (L8) dan RES (L7) dulu.

Sekarang KIN sudah hidup penuh, hanya belum masuk casing.

## 12. Masukkan ke baki

Pindahkan rakitan dari templat ke baki sebagai satu kesatuan, mengikuti urutan render berikut.

![Langkah 2: tombol](gambar/rakit-kartu/langkah-2.png)

1. **Tutup tombol** masuk dari dalam ke tiga lubang, flens dulu. Lalu **tactile** masuk ke soketnya dengan kaki menghadap ke belakang, ditekuk rata. Resistor rebah di celah samping soket. Cek dari depan: tiap tutup tombol bisa ditekan dan berbunyi "klik".

![Langkah 3: e-paper](gambar/rakit-kartu/langkah-3.png)

2. **E-paper** masuk di antara dua rel, kaca menghadap jendela. Lihat dari depan: area gambar harus tepat di tengah jendela. Tahan dengan dua potong double tape tipis di tepi papan, **bukan di belakang kaca**.

![Langkah 4: modul](gambar/rakit-kartu/langkah-4.png)

3. **ESP32** dengan USB-C menghadap dinding atas. Colok kabel USB dari luar sebelum menempelkannya: colokan harus masuk lurus. Kalau terlalu rendah, ganjal papan dengan selembar double tape lagi. Kalau terlalu tinggi, ukur ulang `usb_z` (lihat [13 · Edisi Kartu](13-edisi-kartu.md#2-ukur-posisi-usb-c)).
4. **TP4056, PCF8563, ADXL345** ditempel di kotaknya dengan double tape tipis. ADXL345 harus menempel rata.
5. **Sakelar** masuk dari dalam ke celah di dinding kiri. Geser tuasnya: harus bisa ON dan OFF dari luar.
6. Komponen kecil di zona Z1–Z4, dibungkus kapton, ditempel rata.

![Langkah 5: baterai](gambar/rakit-kartu/langkah-5.png)

7. **Baterai terakhir**, di kotaknya di kiri atas, tidak menumpuk di atas modul atau kabel tebal. PCM menghadap ESP32. Tempel dengan satu potong double tape.

**Cek ketebalan sebelum menutup.** Letakkan penggaris besi melintang di atas bibir baki, di beberapa posisi. Tidak boleh ada yang mengangkat penggaris: kabel yang bertumpuk tiga, ujung kaki yang berdiri, atau gumpalan timah. Rapikan sampai penggaris rata.

- [ ] Sakelar ON, tekan B: layar masih bekerja di dalam baki.

## 13. Tutup, kartu, dan ring

![Langkah 6: tutup baki](gambar/rakit-kartu/langkah-6.png)

1. Letakkan **tutup baki** 0,8 mm di ceruk belakang, **tiga bantalannya menghadap ke baki**, tepat di belakang tiga tombol. Harus duduk rata tanpa ditekan. Kalau melengkung, ada yang terlalu tinggi di bawahnya: kembali ke cek penggaris. Tekan tiap tombol dari depan: harus masih klik, dan tombol tidak terdorong ke belakang.

![Langkah 7: slot kartu dan sekrup](gambar/rakit-kartu/langkah-7.png)

2. Masukkan dua **pasak** slot kartu ke lubang di ujung kanan (dilihat dari belakang).
3. Kencangkan dua **sekrup M2×8** di ujung kiri. Putar sampai terasa berhenti, lalu tambah seperempat putaran saja. Boss PETG bisa pecah kalau dipaksa.
4. Kalau pasak longgar, beri setetes lem CA di lubang pasak, bukan di sekrup, supaya casing masih bisa dibuka.
5. **Kartu** masuk dari sisi yang terbuka. Dorong keluar dengan ibu jari lewat coak setengah lingkaran.
6. **Ring** masuk lewat lubang Ø4,2 mm. Ring yang terlalu tebal bisa membuat lubang retak; pakai ring kunci kecil.

## 14. Nyalakan dan isi di Meja KIN

1. Buka [Meja KIN](https://juanrm229.github.io/kin/meja/) di Chrome atau Edge desktop.
2. Colok KIN dengan kabel USB-C data, tekan B, klik **Sambungkan**, pilih port "USB JTAG/serial debug unit".
3. Klik **Setel ke jam komputer**.
4. Di bagian **4. Saku**, isi nama, WhatsApp, IG, kota, QRIS, orang dekat, dan buku. Cara memakai semua alat ada di [14 · Alat Saku](14-saku-alat.md).
5. Ganti **kode buka** mode hilang dari bawaan `A B C B`.
6. Isi daya sampai penuh sebelum dibawa pergi (±2,5 jam).

Opsional: tulis link WhatsApp dari Meja KIN ke stiker NFC dan tempel di sisi belakang, atau selipkan kartu pelacak ke slot. Baca dulu catatan e-money dan NFC di [13 · Edisi Kartu](13-edisi-kartu.md#kalau-tertinggal-atau-hilang).

## 15. Kalau ada masalah

| Gejala | Penyebab yang paling mungkin | Coba |
|---|---|---|
| Port USB tidak muncul | kabel USB hanya untuk isi daya | ganti kabel data, atau tahan BOOT saat mencolok |
| Upload gagal di tengah | tombol A tertekan (GPIO2 strapping), atau kabel di GPIO9 tertarik | lepas tangan dari tombol, ulangi dengan BOOT |
| Layar diam saja | BUSY atau RES tertukar, kabel SPI longgar | cek L7 dan L8, lalu L3–L6 dengan multimeter (0 Ω ujung ke ujung) |
| Layar bergaris atau setengah | pita FPC tertekuk, atau VCC/GND lemah | jangan tekuk pita, cek L1 dan L2 |
| `"rtc":false` | SDA/SCL tertukar, atau PCF8563 tidak dapat 3V3 | cek S1, S5, S7 |
| `"acc":false` | jumper CS–VCC lupa, SDO mengambang | cek langkah 5.5 |
| Tombol tidak bereaksi | memakai dua kaki yang selalu tersambung | ukur ulang kaki dengan multimeter (langkah 5.6) |
| Tombol bereaksi sendiri | pull-up 100 kΩ tidak tersambung ke 3V3 | cek T7–T9 |
| Tombol tidak klik setelah tutup baki dipasang | tactile 5 mm, atau kabel lewat di tengah punggung tombol dan mengganjal bantalan | pakai 4,3 mm, pindahkan kabel ke pinggir |
| Tidak mengisi daya | SS14 terbalik, atau R_PROG belum terpasang benar | garis SS14 ke arah TP4056; ukur IN+ |
| Baterai di `INFO` 0 atau aneh | pembagi tidak tersambung ke GPIO0 atau GND | cek D4, D9, D12 |
| ESP32 reset saat layar refresh | elko tidak terpasang atau terbalik | cek D10, D11, polaritas elko |
| Tutup baki tidak rata | kabel bertumpuk atau kaki komponen berdiri | ulangi cek penggaris |
| Panas atau bau | hubung singkat | sakelar OFF, cabut USB, cek polaritas, cari timah yang menjembatani pin |

## 16. Daftar periksa akhir

- [ ] Kaca layar bersih, area gambar di tengah jendela
- [ ] Tiga tombol klik dan masing-masing membangunkan KIN
- [ ] `INFO`: `"edition":"kartu"`, `"rtc":true`, `"acc":true`, `"bat"` masuk akal
- [ ] Mengisi daya lewat USB-C, angka baterai naik setelah beberapa menit
- [ ] Sakelar OFF mematikan KIN (layar tetap menampilkan gambar terakhir, itu wajar)
- [ ] Jam benar setelah disetel di Meja KIN
- [ ] Wajah layar, nama, dan WhatsApp sudah diisi di Meja KIN
- [ ] Kode buka mode hilang sudah diganti
- [ ] Tiga kartu (atau pelacak + satu kartu) masuk dan keluar dengan lancar
- [ ] Ring terpasang, tidak ada retak di sekitar lubang
- [ ] Jalankan daftar uji di [09 · Pengujian](09-pengujian.md)
- [ ] Kirim **Laporan rakit** lewat issue template di GitHub, dengan foto bagian dalam sebelum ditutup

## Membuat ulang gambar

Semua gambar di panduan ini dibuat dari kode, jadi bisa diperbarui kalau casing atau tata letaknya berubah:

```powershell
python scripts/gambar-rakit-kartu.py --tabel
python scripts/render-langkah-kartu.py "C:/Program Files/OpenSCAD/openscad.exe"
```

Yang pertama menggambar ilustrasi SVG dan mencetak tabel kabel (perlu Python saja). Yang kedua merender tujuh langkah dan gambar `docs/gambar/kartu-*.png` dari `kin_kartu.scad` (perlu OpenSCAD dan Pillow). Kalau ukuran casing diubah, salin dulu baris `LAYOUT` yang dicetak OpenSCAD ke bagian atas `gambar-rakit-kartu.py`.
