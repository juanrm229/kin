# 05 · Firmware

Firmware KIN S1 ditulis dengan Arduino di atas ESP-IDF, dibangun dengan PlatformIO. Kodenya ada di [`firmware/`](../firmware).

## Membangun dan mengunggah

```bash
cd firmware
pio run -e kin-s1                 # kompilasi
pio run -e kin-s1 -t upload       # unggah lewat USB-C
pio run -e kin-saku -t upload     # edisi Saku (tanpa solder)
pio device monitor                # serial 115200
pio test -e native                # tes logika dunia di komputer (butuh gcc)
```

Env `kin-saku` sama dengan `kin-s1` ditambah `-DKIN_EDITION_SAKU`: ambang baterai disesuaikan dengan papan ekspansi, pembacaan baterai mengenali USB yang dicolok, dan pull-up internal tombol ditahan selama deep sleep. Rinciannya di [12-edisi-saku.md](12-edisi-saku.md).

Versi yang dikunci: `espressif32 @ 6.9.0` (Arduino core 2.0.x) dan `GxEPD2 @ 1.6.2`. Saat ini RAM terpakai ±14% dan flash ±64%.

Kalau unggah gagal karena port tidak muncul: tahan **BOOT**, tekan **RESET**, lepas BOOT, lalu ulangi. Ini hanya perlu sekali. Setelah firmware KIN terpasang, USB CDC selalu aktif saat KIN bangun.

## Struktur

| File | Isi |
|---|---|
| `include/config.h` | Peta pin, alamat I2C, waktu tick, ambang baterai. **Satu-satunya file yang perlu diubah kalau pengawatanmu berbeda.** |
| `src/main.cpp` | Siklus bangun → kerja → tidur. Membedakan bangun karena tombol, gerakan, atau timer. |
| `src/world.h/.cpp` | Mesin dunia. Salinan persis `web/world.js` dengan matematika bilangan bulat yang sama. |
| `src/ui.h/.cpp` | Layar: beranda, daftar, teks panjang, navigasi tombol. |
| `src/art.h/.cpp` | Gambar kamar: jendela, cuaca, rak, loteng, tanaman, lampu, sosok KIN. |
| `src/hal.h/.cpp` | Driver kecil untuk PCF8563, ADXL345, baterai, dan tombol. |
| `src/storage.h/.cpp` | LittleFS: snapshot dunia (`/world.bin`, dengan CRC) dan log kejadian (`/log.bin`). |
| `src/soullink.h/.cpp` | ESP-NOW untuk menukar titipan antar-KIN. |
| `src/serialcmd.h/.cpp` | Perintah serial untuk Meja KIN. |
| `src/tools.h/.cpp` | Alat Saku: kalender, sholat, QR, buku, Lingkar, mode hilang. Port dari `web/tools.js`, tanpa Arduino. |
| `src/toolstore.h/.cpp` | Menyimpan alat Saku di `/tools.bin` dan menjalankan perintah serialnya. |
| `test/test_world/`, `test/test_tools/` | Tes Unity yang memastikan C++ sama dengan JavaScript. |

## Siklus hidup

```
            ┌──────── timer 15 menit ────────┐
            │                                ▼
  deep sleep ◄── simpan bila berubah ── geser hari, gambar ulang (partial)
     ▲   ▲                                   
     │   └── 45 dtk tanpa tombol ── mode interaktif ◄── tombol A/B/C
     │                                     ▲
     └──────── catat menit gerak ◄── ADXL345 INT (bergerak / diam / ketuk)
```

- **Bangun karena timer**: dunia digeser ke jam sekarang, layar di-refresh sebagian, lalu refresh penuh setiap 4 tick (sejam sekali) untuk membersihkan bayangan e-paper. Saat baterai lemah (< 3,45 V), tick melambat menjadi 60 menit.
- **Bangun karena tombol**: tombol pertama langsung diproses (tidak ada tekan untuk membangunkan saja), lalu KIN tetap bangun selama 45 detik setelah tombol terakhir. Saat USB tersambung ke Meja KIN, waktunya 10 menit.
- **Bangun karena gerakan**: ADXL345 dalam mode *activity* (12,5 Hz, low power) membangunkan KIN saat mulai bergerak, lalu beralih ke mode *inactivity*. Saat diam 45 detik, lama gerakan dihitung. Gerakan minimal 2 menit dicatat sebagai *Jalan bersama*.
- **Soul Link**: pilih Temani → Soul Link. KIN menunggu 20 detik. Ketukkan dua KIN (ketukan terdeteksi ADXL345). Keduanya bertukar paket 16 byte lewat ESP-NOW di kanal 1 dengan daya 2 dBm, dan hanya menerima kalau ketukan kedua KIN jatuh dalam 1,5 detik.
- **Baterai habis** (< 3,30 V): layar terakhir "KIN tertidur", lalu KIN hanya bangun karena tombol.

## Penyimpanan

- `/world.bin`: struct `World` utuh dengan CRC32, ditulis atomik lewat `/world.tmp`. Hanya ditulis kalau digest dunia berubah, untuk menghemat flash.
- `/log.bin`: satu catatan 8 byte per tindakan: `t` (menit, u32), `op`, `arg`, `crc16`. Dari seed + kelahiran + log ini, seluruh hidup KIN bisa disusun ulang. Lihat [07-dunia-kin.md](07-dunia-kin.md#log-kejadian).
- Di RTC memory (bertahan selama deep sleep): salinan dunia, sehingga KIN tidak perlu membaca flash setiap bangun.

## Perintah serial

Baud 115200, satu perintah per baris. Meja KIN memakai perintah yang sama.

| Perintah | Jawaban |
|---|---|
| `HELP` | daftar perintah |
| `INFO` | satu baris JSON: `fw, name, seed, day, t, time, bat, pct, museum, diary, forgot, log, rtc, acc` |
| `TIME 2026-12-02T14:05:00` | menyetel PCF8563 ke jam lokal. Dunia tidak pernah mundur |
| `EXPORT` | buku harian dalam teks biasa, diakhiri `END` |
| `DUMP` | `SEED`, `BIRTH`, `NAME`, lalu baris `LOG <hex>`, diakhiri `END` (cadangan) |
| `SELFTEST` | menjalankan skrip determinisme bersama. Harus `OK` dengan digest `1880201507` |
| `RESET YA` | menghapus hidup ini dan melahirkan KIN baru dengan seed acak. Isian Saku tidak ikut terhapus |
| `ALAT`, `SET`, `QR`, `BUKU`, `TEMAN`, `TANGGAL`, `HILANG` | alat Saku, lihat [14 · Alat Saku](14-saku-alat.md#perintah-serial) |

## Kalau jam hilang

Kalau PCF8563 kehilangan daya (bit VL menyala), KIN melanjutkan dari menit terakhir yang ia ingat dan menampilkan "Jamku berhenti". Dunia tetap berjalan, dan begitu jam disetel lewat Meja KIN, KIN menyusul. Jam yang disetel mundur tidak membuat dunia mundur: KIN hanya menunggu.

## Mengubah layar

Simulator di `web/sim.js` adalah port langsung dari `ui.cpp` dan `art.cpp` yang memakai font yang sama (glcdfont Adafruit GFX). Kalau kamu mengubah tampilan di firmware, ubah juga simulatornya supaya keduanya tetap sama piksel demi piksel. Cara paling cepat mencoba ide tampilan adalah di simulator dulu.

## Mengubah aturan dunia

Aturan dunia ada di dua tempat yang harus selalu sama: `web/world.js` (acuan) dan `firmware/src/world.cpp`. Langkahnya:

1. Ubah `web/world.js`, lalu jalankan `node --test tests/world.test.mjs`.
2. Kalau digest skrip berubah, perbarui `tests/vectors.json` dan `SELFTEST_DIGEST` di `world.h`.
3. Terapkan perubahan yang sama di `world.cpp`. CI (`pio test -e native`) akan gagal kalau keduanya berbeda.
4. Kalau struct `World` berubah, naikkan `version` dan tulis migrasi di `storage.cpp` supaya KIN yang sudah hidup tidak kehilangan ingatannya.
