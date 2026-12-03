# 03 · Perakitan

Waktu: ±3 jam termasuk uji. Tingkat: menyolder kabel ke pad modul. Tidak ada komponen SMD yang perlu dilepas.

## Peta pin

| ESP32-S3 SuperMini | Ke | Catatan |
|---|---|---|
| **5V** | TP4056 **IN+** dan katoda (garis) dioda SS14 | Saat USB dicolok, 5V mengisi baterai lewat TP4056. Saat dicabut, baterai memberi daya lewat dioda. |
| **GND** | TP4056 **OUT−**, GND kedua mik, GND microSD, kaki pendek LED, tombol, resistor 100k bawah | Satu titik bintang di dekat ESP32 kalau bisa. |
| **3V3** | VDD mik A, VDD mik B, 3V3 microSD, **L/R mik B** | |
| GPIO4 | SCK mik A dan mik B | |
| GPIO5 | WS mik A dan mik B | |
| GPIO6 | SD mik A dan mik B | Dua mik berbagi satu kabel data: A mengisi slot kiri, B slot kanan. |
| GPIO10 | CS microSD | |
| GPIO11 | MOSI microSD | |
| GPIO12 | SCK/CLK microSD | |
| GPIO13 | MISO microSD | |
| GPIO2 | tombol, kaki lain ke GND | Pull-up internal. GPIO2 bisa membangunkan dari deep sleep. |
| GPIO7 | resistor 1 kΩ, lalu kaki panjang LED | Kaki pendek LED ke GND. |
| GPIO1 | titik tengah pembagi: 100 kΩ ke TP4056 **B+**, 100 kΩ ke GND | Membaca tegangan baterai. |
| GPIO8 / GPIO9 | SDA / SCL PCF8563 (opsional) | |

| Mik INMP441 | A (sisi tombol) | B (sisi USB-C) |
|---|---|---|
| L/R | **GND** (kanal kiri) | **3V3** (kanal kanan) |
| SCK, WS, SD | GPIO4, GPIO5, GPIO6 | GPIO4, GPIO5, GPIO6 |
| VDD, GND | 3V3, GND | 3V3, GND |

| TP4056 | Ke |
|---|---|
| IN+ | 5V ESP32 |
| IN− | (sudah tersambung ke OUT− di modul) biarkan |
| B+ / B− | merah / hitam baterai |
| OUT+ | kaki tengah sakelar geser; kaki pinggir sakelar ke anoda SS14 |
| OUT− | GND ESP32 |

Pengisian lewat USB-C ESP32, jadi USB-C milik TP4056 tidak dipakai dan tetap tersembunyi di dalam casing. Saat diisi, SIMAK menyala walau sakelar mati. Itu normal: daya datang dari USB.

### Jalur daya

```
USB-C ESP32 ─ 5V ─┬─────────────→ TP4056 IN+ ─ B+/B− ─ LiPo
                  │                   OUT+
                  │                    │
                  └──◄── SS14 ◄── sakelar
```

Dioda membuang ±0,3 V, jadi SIMAK berhenti saat baterai 3,40 V (ambang di firmware), sekitar 85% kapasitas terpakai.

## Langkah

### 1. Ukur dulu, baru cetak

Ukuran modul hobi berbeda antar penjual. Ukur dengan jangka sorong, lalu ubah angka di bagian `[Modul]` [`hardware/simak.scad`](../hardware/simak.scad):

- `mic_w`: sisi papan INMP441, dan `mic_port`: posisi lubang suara dari pojok papan
- `esp`, `sd`, `tp`, `bat`: lebar, tinggi, dan tebal tiap modul

Render ulang dengan `python hardware/render.py`. Kalau ada yang menabrak atau keluar casing, OpenSCAD berhenti dengan pesan seperti `ESP32 menabrak microSD`. Konsol juga mencetak jarak lubang mikrofon. Catat angkanya untuk `simak.txt`.

Cetak `simak_coupon.stl` lebih dulu (±10 menit) untuk mengecek boss sekrup, lubang USB-C, dan rangka mikrofon. Setelah pas, cetak bagian lain:

| Berkas | Cetak |
|---|---|
| `simak_front.stl` | muka menghadap bed, tanpa support |
| `simak_cover.stl` | sisi luar menghadap bed |
| `simak_cap.stl` | flens menghadap bed |

PETG atau PLA+, layer 0,2 mm, 3 dinding, infill 20%.

### 2. Flash dan uji di meja (sebelum menyolder)

Format kartu microSD sebagai FAT32 di komputer, lalu masukkan ke modul.

```powershell
cd simak\firmware
pio run -t upload
```

Kalau upload gagal, tahan tombol BOOT di ESP32 sambil mencolok USB, lalu ulangi.

Sambung semua modul dengan kabel jumper di breadboard sesuai peta pin, **tanpa baterai** (daya dari USB). Buka monitor serial (`pio device monitor`), ketik `INFO`. Lalu:

1. Bicara di dekat mik selama 2 detik. Serial menampilkan `REKAM R00001 (suara)` dan LED menyala.
2. Diam 2 menit, atau ketik `STOP`.
3. Cabut dan colok lagi USB. Drive bernama SIMAK muncul. Buka `REKAMAN\R00001.wav` dan dengarkan.
4. Uji arah: rekam sambil bertepuk 30 cm di samping mik A, lalu di samping mik B. Jalankan `python -m simak proses <wav> --tanpa-ai`. Laporan harus menunjukkan dua "pembicara" di kiri dan kanan. Kalau terbalik, isi `tukar_kanal=1` di `simak.txt`.

### 3. Siapkan modul

- Lepas header pin kalau sudah terpasang. Kabel disolder langsung ke pad supaya tipis.
- Lapisi bagian bawah ESP32, modul microSD, dan TP4056 dengan kapton.
- **Mikrofon:** potong double tape busa seukuran papan, lubangi tepat di posisi lubang suara (pakai paku panas atau pelubang kertas kecil). Busa ini menjadi gasket: suara masuk lewat lubang casing langsung ke mik, tanpa bocor ke rongga dalam.

### 4. Solder

Urutan yang memudahkan: kabel mik dulu (paling sulit dijangkau nanti), lalu microSD, tombol dan LED, terakhir jalur daya.

1. Mik A dan mik B: 6 kabel masing-masing, panjang ±50 mm. Jalin SCK, WS, dan SD dari kedua mik menjadi satu sebelum ke ESP32.
2. microSD: 6 kabel, ±25 mm.
3. Tombol, LED (dengan resistor 1 kΩ di kaki panjang), pembagi 100k/100k.
4. Jalur daya: TP4056 IN+ ke 5V, OUT− ke GND, OUT+ ke sakelar, sakelar ke anoda SS14, katoda SS14 ke 5V.
5. **Sebelum menyambung baterai:** ukur dengan multimeter bahwa B+ dan B− tidak terhubung singkat, dan polaritas kabel baterai sesuai tanda di TP4056.
6. Sambung baterai. Sakelar ON. LED berkedip singkat tiap 4 detik: SIMAK sedang mendengar.

### 5. Masukkan ke casing

1. Tempel mik A di rangka **sisi tombol**, mik B di rangka **sisi USB-C**, dengan sisi chip menghadap ke dalam (lubang suara papan menempel busa, busa menempel pelat).
2. Masukkan tutup tombol dari dalam.
3. Tempel ESP32 (USB-C menempel dinding), TP4056, microSD, dan baterai ke tutup belakang dengan double tape busa. Ukiran tipis di tutup menunjukkan tempat masing-masing.
4. LED: tekuk kakinya supaya kubahnya masuk ke lubang LED.
5. Sakelar geser: tuasnya keluar lewat celah di dinding bawah.
6. Tutup, pasang empat sekrup M2×10.
7. Colok ke laptop, buka `simak.txt`, isi `jarak_mm` dengan angka dari OpenSCAD (bawaan 59).

## Masalah umum

| Gejala | Penyebab | Perbaikan |
|---|---|---|
| LED berkedip cepat terus | kartu SD tidak terbaca | cek kabel CS/MOSI/SCK/MISO, format FAT32, coba kartu lain |
| Rekaman sunyi atau berdesis | L/R kedua mik sama, atau SD mik lepas | ukur L/R: mik A ke GND, mik B ke 3V3 |
| Satu kanal sunyi | VDD atau GND satu mik lepas | cek kanal di Audacity: kiri = A, kanan = B |
| Suara sangat pelan | penguatan rendah | `penguatan=30` di `simak.txt` |
| Sering terpicu tanpa orang bicara | AC atau kipas berisik | `kepekaan=rendah` |
| Laporan: satu orang terbelah dua | `jarak_mm` salah, atau gema kuat | ukur jarak lubang, letakkan SIMAK jauh dari dinding |
| Drive tidak muncul | SIMAK sedang menutup rekaman | tunggu 2 detik; atau kabel USB hanya untuk daya |
| Upload gagal setelah firmware terpasang | mode USB TinyUSB | tahan BOOT saat mencolok |
