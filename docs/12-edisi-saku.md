# 12 · Edisi Saku (tanpa solder)

> KIN yang sama, dirakit hanya dengan kabel jumper, breadboard mini, dan lem tembak.

KIN Saku memakai firmware, dunia, Meja KIN, dan semua fitur yang sama dengan S1. Bedanya ada di cara merakit: **tidak ada satu titik solder pun.** Semua modul dibeli dengan header yang sudah terpasang, lalu disambung dengan kabel dupont. Akibatnya badannya lebih besar, jadi Saku bukan gantungan tas lagi. Ia lebih cocok di saku jaket, di tas, atau berdiri di meja.

![Gambar urai KIN Saku](gambar/saku-urai.png)

| | KIN S1 | KIN Saku |
|---|---|---|
| Solder | ±70 titik dan satu resistor SMD | **tidak ada** |
| Ukuran | 46 × 72 × 19 mm | 62 × 100 × 36 mm |
| Pengisi baterai | TP4056 dimodifikasi ke 250 mA | papan ekspansi ESP32-C3, 500 mA |
| Baterai | LiPo 500 mAh | LiPo 1000 mAh dengan konektor PH2.0 |
| Perkiraan daya tahan | ±2–3 bulan | ±4–5 bulan |
| Sakelar ON/OFF | ada | tidak ada. Cabut konektor baterai kalau mau disimpan lama. |
| Modal | ±Rp345 ribu | ±Rp330 ribu (±Rp370 ribu dengan ongkir) |
| Firmware | `pio run -e kin-s1` | `pio run -e kin-saku` |

> **Status:** desain Saku belum pernah dirakit. Casing sudah dirender (STL manifold), firmware `kin-saku` terkompilasi, tapi ukuran papan ekspansi, posisi USB, dan konsumsi daya masih perlu dicek di unit pertama. Cetak kupon uji dulu, dan kirim Laporan rakit kalau kamu mencobanya.

## Cara kerjanya tanpa solder

- **Papan ekspansi ESP32-C3 SuperMini** (sering disebut HW-566) punya soket baterai JST-PH2.0, pengisi LiPo 500 mA, dan header untuk semua pin. ESP32-C3 cukup ditancapkan di atasnya. Ini menggantikan TP4056, MCP1700, dioda, dan sakelar di S1.
- **Breadboard mini 170 lubang** menjadi "bus" bersama: 3V3, GND, SDA, SCL, dan pembagi tegangan baterai. Resistor dan kapasitor ditancapkan langsung.
- **Tombol tactile** ditanam di soket cetak pada muka depan. Kabel dupont betina ditancapkan ke kakinya, lalu dikunci lem tembak.
- **Pull-up tombol** memakai pull-up internal ESP32-C3. Firmware `kin-saku` menahannya tetap aktif selama deep sleep, jadi tidak perlu resistor 100 kΩ.
- **Pembagi 1M/1M** di breadboard membaca pin 5V papan ekspansi. Saat dicolok USB pin ini ±5 V, jadi firmware tahu baterai sedang diisi dan menampilkan "baterai sedang diisi".

## Daftar belanja

Harga yang ada link-nya dicek di Tokopedia pada **2 Desember 2026**. Yang ditandai *perkiraan* belum dicek langsung. Harga dan stok cepat berubah.

| No | Komponen | Jml | Harga | Toko atau kata kunci | Catatan |
|---:|---|---:|---:|---|---|
| 1 | ESP32-C3 SuperMini, **header sudah disolder** | 1 | Rp22.500 | [Akhishop](https://www.tokopedia.com/akhishop/esp32-c3-super-mini-development-module-4mb-1731921486101775718) (Surabaya) | Pilih varian "Sudah Tersolder". Alternatif: [Mechatron](https://www.tokopedia.com/mechatron/esp32-c3-super-mini-wifi-wireless-bluetooth-esp32-c3-sudah-solder-belum-ditest-087c2). |
| 2 | Papan ekspansi ESP32-C3 SuperMini | 1 | Rp19.500 | [Fortuna Jogja](https://www.tokopedia.com/fortunajogja/esp32-c3-super-mini-wifi-wireless-bluetooth-esp32-c3-expansion-board-1736674948718429280) | Pastikan di foto ada **soket baterai putih (JST)**. Tanyakan apakah harga itu papan saja. |
| 3 | E-paper WeAct 1,54" SSD1681 | 1 | Rp121.000 | [Syalis](https://www.tokopedia.com/syalis-electrical/weact-studio-1-54-inch-black-white-epaper-module-epaper-display-driver-ic-ssd1681-syalis-1731140617723020668) | Sama dengan S1. Tanyakan apakah header 8 pin sudah terpasang. |
| 4 | GY-291 ADXL345 | 1 | Rp24.500 | [Fortuna Jogja](https://www.tokopedia.com/fortunajogja/adxl345-gy-291-digital-3-axis-accelerometer-of-gravity-adxl-345) | **Tulis di catatan pesanan: "mohon header disolderkan".** |
| 5 | RTC PCF8563 | 1 | Rp19.700 | [Fortuna Jogja](https://www.tokopedia.com/fortunajogja/modul-rtc-pcf8563-i2c-protocol-cmos-real-time-clock-board) | Sama, minta header disolderkan. |
| 6 | LiPo 3,7 V 1000 mAh, konektor PH2.0, dengan PCM | 1 | Rp34.000 | [`523450`](https://www.tokopedia.com/find/523450) atau `lipo 1000mah ph2.0` | *perkiraan*. Ukuran maks 50 × 34 × 6 mm. Lihat [polaritas](#cek-polaritas-baterai). |
| 7 | Breadboard mini 170 lubang (SYB-170) | 1 | Rp5.000 | `breadboard mini 170` | *perkiraan*. 47 × 35 mm, ada perekat di bawahnya. |
| 8 | Kabel jumper female–female 10 cm | 1 set (40) | Rp8.000 | `kabel jumper female female 10cm` | *perkiraan*. Terpakai 12. |
| 9 | Kabel jumper male–female 10 cm | 1 set (40) | Rp8.000 | `kabel jumper male female 10cm` | *perkiraan*. Terpakai 19. |
| 10 | Tactile switch 6×6×5 mm | 3 | Rp1.500 | `tactile switch 6x6x5` | *perkiraan* |
| 11 | Resistor 1 MΩ dan kapasitor keramik 100 nF | 2 + 1 | Rp1.000 | | *perkiraan* |
| 12 | Double tape busa 1 mm | 1 | Rp5.000 | | *perkiraan* |
| 13 | Sekrup M2×6 | 4 | Rp3.000 | | *perkiraan* |
| 14 | Lem tembak (batang) | 2 | Rp2.000 | | *perkiraan*. Alat lem tembak tidak dihitung. |
| 15 | Jasa solder header (kalau toko mengenakan biaya) | | Rp5.000 | | *perkiraan*. Banyak toko gratis. |
| 16 | Cetak casing PETG (jasa) | ±60 g | Rp50.000 | `jasa 3d print petg` | *perkiraan*. Kirim keempat file `kin_saku_*.stl`. |

**Total ±Rp329.700**, atau ±Rp370 ribu dengan ongkir dari 4–5 toko. Daftar dalam bentuk CSV: [hardware/bom/bom-saku.csv](../hardware/bom/bom-saku.csv).

Alat yang dibutuhkan cuma **lem tembak, obeng kecil, dan multimeter** (multimeter tetap sangat disarankan untuk cek polaritas baterai). Tidak perlu solder.

### Kalau toko tidak mau menyolderkan header

Cari varian lain dengan kata kunci `gy-291 sudah solder` atau `pcf8563 header terpasang`, atau minta tolong toko elektronik atau tukang servis HP terdekat. Menyolder 8 header pin hanya butuh beberapa menit bagi mereka.

## Peta pin

Sama persis dengan S1 (lihat [04-pengawatan.md](04-pengawatan.md#peta-pin-esp32-c3-supermini)), kecuali tombol tanpa resistor dan pembagi baterai yang membaca pin 5V.

**Pegangan utamanya selalu tulisan di papan ekspansimu.** Papan dari penjual berbeda bisa punya urutan header berbeda. Kalau header papan ekspansimu betina, bukan jantan, ganti kabel female–female di bawah dengan male–female.

## Tata letak breadboard

Breadboard mini 170 punya 17 kolom. Tiap kolom terbagi dua: lubang **a–e** (atas) dan **f–j** (bawah). Lima lubang dalam satu kolom-setengah saling tersambung, dan tidak ada rel daya di pinggir. Jadi setiap "rel" di bawah ini adalah satu kolom-setengah.

| Kolom | Nama | Yang ditancapkan (5 lubang) |
|---|---|---|
| 1 atas | **3V3** | pin 3V3 papan ekspansi · VCC e-paper · VCC ADXL345 · CS ADXL345 · VCC PCF8563 |
| 4 atas | **GND** | pin GND papan ekspansi · GND e-paper · GND ADXL345 · SDO ADXL345 · jembatan ke kolom 4 bawah |
| 7 atas | **SDA** | GPIO8 · SDA ADXL345 · SDA PCF8563 |
| 10 atas | **SCL** | GPIO9 · SCL ADXL345 · SCL PCF8563 |
| 4 bawah | **GND2** | jembatan dari kolom 4 atas · GND PCF8563 · GND rantai tombol · kaki R2 · kaki kapasitor 100 nF |
| 6 bawah | **SENSE** | kaki R2 · kaki kapasitor 100 nF · kaki R1 · GPIO0 |
| 8 bawah | **5V** | kaki R1 · pin 5V papan ekspansi |

- **Jembatan** cukup dari sepotong kaki resistor sisa atau kawat tunggal (kabel UTP), ditekuk melintasi parit tengah.
- **R1 dan R2** keduanya 1 MΩ. R2 dan kapasitor menyambung kolom 4 ke 6, R1 menyambung kolom 6 ke 8. Jarak dua kolom (5,08 mm) pas untuk kaki resistor yang ditekuk.
- **CS ADXL345 ke 3V3** memilih mode I2C. **SDO ke GND** memilih alamat 0x53 yang dipakai firmware.

## Daftar kabel

### Female–female (dari pin ke pin, 12 kabel)

| Dari | Ke |
|---|---|
| e-paper CLK (atau SCL) | GPIO6 |
| e-paper DIN (atau SDA) | GPIO7 |
| e-paper CS | GPIO10 |
| e-paper D/C | GPIO21 |
| e-paper RST (atau RES) | GPIO1 |
| e-paper BUSY | GPIO20 |
| ADXL345 INT1 | GPIO5 |
| tombol A, kaki sinyal | GPIO2 |
| tombol B, kaki sinyal | GPIO3 |
| tombol C, kaki sinyal | GPIO4 |
| tombol A, kaki GND kedua | tombol B, kaki GND pertama |
| tombol B, kaki GND kedua | tombol C, kaki GND pertama |

### Male–female (ujung jantan masuk breadboard, 19 kabel)

| Kolom breadboard | Ujung betina ke |
|---|---|
| 1 atas (3V3) | pin 3V3 papan ekspansi, VCC e-paper, VCC ADXL345, CS ADXL345, VCC PCF8563 |
| 4 atas (GND) | pin GND papan ekspansi, GND e-paper, GND ADXL345, SDO ADXL345 |
| 7 atas (SDA) | GPIO8, SDA ADXL345, SDA PCF8563 |
| 10 atas (SCL) | GPIO9, SCL ADXL345, SCL PCF8563 |
| 4 bawah (GND2) | GND PCF8563, tombol A kaki GND pertama |
| 6 bawah (SENSE) | GPIO0 |
| 8 bawah (5V) | pin 5V papan ekspansi |

### Kaki tombol

Tactile 6×6 punya empat kaki. Dua kaki di sisi yang sama selalu tersambung di dalam, dan tombol menyambungkan sisi kiri ke sisi kanan saat ditekan. Cek dengan multimeter mode bunyi kalau ragu.

- Satu sisi: **kaki sinyal** ke GPIO. Kaki satunya di sisi itu dibiarkan.
- Sisi lain: dua kaki GND. Kaki pertama menerima GND, kaki kedua meneruskan GND ke tombol berikutnya (rantai A → B → C). Tombol C cuma butuh kaki GND pertama.

Soket tombol di casing punya celah di kedua sisi kaki. Setelah kabel ditancapkan, isi celah itu dengan lem tembak supaya kabel dan tombol tidak lepas.

## Merakit

Waktu: ±2 jam, belum termasuk mencetak casing.

### 1. Cetak kupon uji

Cetak `hardware/case/stl/kin_saku_coupon.stl` (15 menit). Kupon berisi satu soket tombol, satu boss sekrup, dan satu lubang USB-C:

- [ ] Tactile 6×6 masuk ke soket tanpa dipaksa, tutup tombol bergerak bebas
- [ ] Sekrup M2×6 menggigit boss
- [ ] Colokan USB-C masuk penuh lewat lubang dinding

Kalau sesak atau longgar, ubah angkanya di `hardware/case/kin_saku.scad`, render ulang, lalu cetak kupon lagi.

### 2. Ukur posisi USB-C sebelum mencetak casing

Lubang USB di dinding harus pas dengan colokan ESP32. Posisinya bergantung pada tebal papan ekspansi dan double tape yang kamu pakai, jadi ukur dulu:

1. Tancapkan ESP32-C3 ke papan ekspansi.
2. Tempel papan ekspansi di belakang papan e-paper dengan double tape, menyamping, dengan USB-C mengarah ke sisi kanan (dilihat dari depan layar) dan ujung colokannya sejajar tepi kanan. Hindari header 8 pin e-paper.
3. Letakkan layar menghadap meja. Ukur **tinggi pusat lubang USB-C dari meja**, lalu tambah 1,4 mm. Itu `usb_z` (bawaan 21,0).
4. Ukur **jarak pusat USB-C ke tepi atas papan e-paper**. `usb_y` = 46,5 dikurangi angka itu (bawaan 23,3, yaitu 23,2 mm di bawah tepi atas).
5. Ubah kedua angka di `kin_saku.scad`, lalu render STL:

```bash
openscad -D 'part="front"' -o hardware/case/stl/kin_saku_front.stl hardware/case/kin_saku.scad
```

### 3. Uji di meja sebelum masuk casing

1. Pasang semua kabel sesuai tabel di atas, **kecuali baterai**.
2. Colok USB-C ke komputer dan flash firmware:

```bash
cd firmware
pio run -e kin-saku -t upload
pio device monitor
```

3. Ketik `SELFTEST`. Hasilnya harus `SELFTEST 1880201507 OK`.
4. Ketik `INFO`. Harus ada `"edition":"saku"`, `"rtc":true`, dan `"acc":true`.
5. [Cek polaritas baterai](#cek-polaritas-baterai), lalu colok baterai ke soket JST papan ekspansi.
6. Cabut USB. Layar tetap jalan dari baterai. Lakukan [kalibrasi](#kalibrasi-tegangan-baterai) sekali.
7. Uji tombol A, B, C, dan goyangkan ADXL345 saat KIN tidur.

### 4. Masukkan ke casing

![Bagian dalam KIN Saku](gambar/saku-dalam.png)

1. Tutup tombol masuk ke lubangnya dari dalam, flens menghadap ke belakang.
2. Tactile masuk ke soketnya dengan tombol menghadap ke depan. Tancapkan kabelnya, lalu kunci dengan lem tembak di celah soket.
3. Panel e-paper masuk ke kantong jendela, di antara dua rel. Bersihkan debu dulu.
4. Papan e-paper bersama papan ekspansi yang sudah ditempel masuk, USB-C ke lubang dinding.
5. Di sisi dalam tutup: baterai ditempel di bagian atas (di antara dua rusuk, sisi yang sama dengan tulisan "KIN" di luar), breadboard ditempel di bagian bawah dengan perekat bawaannya.
6. Lipat kabel ke ruang tengah. Tidak ada kabel yang boleh terjepit di bibir tutup.
7. Pasang tutup dan empat sekrup M2×6. Jangan terlalu kencang.

### 5. Setel jam

Sama dengan S1: buka Meja KIN, sambungkan, lalu **Setel ke jam komputer**. Lihat [03-perakitan.md](03-perakitan.md#6-setel-jam-di-meja-kin-2-menit).

## Cek polaritas baterai

Konektor JST-PH2.0 **tidak punya standar polaritas.** Ada baterai yang kabel merahnya di kiri, ada yang di kanan. Baterai yang terbalik akan langsung merusak papan ekspansi.

1. Lihat tanda `+` dan `−` di dekat soket baterai papan ekspansi.
2. Ukur steker baterai dengan multimeter, atau lihat warna kabel: merah = +.
3. Kalau terbalik, pindahkan pin di steker: angkat lidah plastik kecil di tiap lubang dengan jarum, tarik kabelnya, lalu tukar posisinya. **Satu per satu, jangan sampai kedua kabel bersentuhan.**

## Kalibrasi tegangan baterai

Papan ekspansi menaruh sebuah komponen pengaman di antara baterai dan pin 5V, jadi tegangan yang dibaca sedikit lebih rendah daripada di baterai. Firmware menambahkan `BAT_SENSE_DROP_MV` (bawaan 100 mV) untuk mengimbanginya.

Selama USB dicolok, firmware selalu melaporkan `"bat":4200` karena baterai sedang diisi. Jadi kalibrasi dilakukan dengan multimeter saat USB **tidak** dicolok:

1. Cabut USB. Ukur tegangan di soket baterai papan ekspansi (kaki + dan −).
2. Ukur tegangan di pin 5V papan ekspansi terhadap GND.
3. Selisih keduanya adalah nilai `BAT_SENSE_DROP_MV`. Ubah angkanya di `firmware/include/config.h`, di blok `KIN_EDITION_SAKU`, lalu flash ulang.

## Daya

Perkiraan dari datasheet, **belum diukur**:

| Bagian | Arus saat tidur |
|---|---:|
| ESP32-C3 deep sleep dan regulator ME6211 di SuperMini | ±60 µA |
| Regulator dan pengisi di papan ekspansi | ±80 µA |
| ADXL345 mode gerak | ±25 µA |
| E-paper, PCF8563, pembagi 1M/1M | ±5 µA |
| Rata-rata bangun tiap 15 menit dan refresh layar | ±70 µA |
| **Total** | **±240 µA** |

Dengan 1000 mAh dan 80% kapasitas yang terpakai: ±3.300 jam, atau **±4–5 bulan** per isi daya. Pemakaian aktif (banyak menekan tombol, Soul Link) menurunkannya. Cara mengukur sama dengan [08-daya.md](08-daya.md).

## Keselamatan

Semua catatan di [11-keselamatan.md](11-keselamatan.md) berlaku. Tambahan untuk Saku:

- Papan ekspansi mengisi dengan **500 mA**. Pakai baterai **minimal 1000 mAh** supaya arusnya tetap 0,5C. Jangan pakai baterai 500 mAh dari S1 dengan papan ini.
- Pakai baterai yang **ada PCM-nya** (papan kecil di ujung baterai, di bawah selotip). Papan ekspansi tidak punya proteksi kosong-dalam.
- Cek polaritas JST **setiap kali** ganti baterai.
- Jangan biarkan kaki logam tombol atau resistor menyentuh pin di papan lain. Kalau perlu, bungkus dengan selotip kertas.

## File

| File | Isi |
|---|---|
| [`hardware/case/kin_saku.scad`](../hardware/case/kin_saku.scad) | casing parametrik |
| `hardware/case/stl/kin_saku_front.stl` | muka depan |
| `hardware/case/stl/kin_saku_lid.stl` | tutup belakang (dicetak sisi luar di bawah) |
| `hardware/case/stl/kin_saku_buttons.stl` | tiga tutup tombol |
| `hardware/case/stl/kin_saku_coupon.stl` | kupon uji |
| [`hardware/bom/bom-saku.csv`](../hardware/bom/bom-saku.csv) | daftar bahan |
