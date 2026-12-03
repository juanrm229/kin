# Catatan perubahan

Format mengikuti [Keep a Changelog](https://keepachangelog.com/id-ID/1.1.0/). Versi firmware ditulis sebagai `s1-MAJOR.MINOR.PATCH`.

## [Belum dirilis]

### Ditambahkan
- **SIMAK** (`simak/`), produk baru: perekam rapat seukuran kartu ATM (86 × 54 × 11 mm, ±Rp330 ribu). Firmware ESP32-S3 (dua INMP441, VAD bilangan bulat, cincin 1 s, WAV stereo ke microSD lewat task penulis, USB flashdisk, tombol penting/tugas/jeda privasi, LED rekam yang tidak bisa dimatikan), pendamping Python (arah suara GCC-PHAT + nada untuk siapa bicara, Whisper lokal, nama dari perkenalan, perintah suara dari transkrip, notulen dengan Claude atau tanpa AI, tugas lintas rapat, statistik dan saran rapat, laporan HTML), casing OpenSCAD dengan cek tabrakan, dokumen dan CI `simak.yml`. Firmware terkompilasi tetapi belum diuji di perangkat
- **KIN Kartu Waveshare** (`docs/16-edisi-waveshare.md`): casing `hardware/case/kin_waveshare.scad` seukuran kartu ATM (85,6 × 54 × 12,1 mm) untuk papan jadi Waveshare ESP32-S3-ePaper-1.54, tanpa solder. Ukuran papan diambil dari model STEP resmi Waveshare dan diuji tabrakan terhadap casing. STL, `hardware/bom/bom-waveshare.csv`, dan `scripts/render-waveshare.py`. Firmware untuk papan ini belum ada
- **Alat Saku** di semua edisi (`docs/14-saku-alat.md`), tombol C di layar rumah:
  - kartu nama dan QRIS di layar, dengan encoder QR sendiri (versi 1–10) yang dicek oleh pembaca independen (`scripts/check-qr.mjs`)
  - jadwal sholat (sudut Kemenag, ihtiyat 2 menit), tanggal Hijriah dengan koreksi, pasaran Jawa, tanggal penting, info Ramadan
  - pelacak buku: halaman, beruntun, laju, perkiraan selesai, statistik 14 hari; buku selesai tampil di meja kamar
  - Lingkar: Sapa hari ini, Makna malam ini, Jalan kagum, Syal KIN, Temu (tukar kartu nama lewat ESP-NOW), Kenalan
  - mode hilang: tanda "HALO, PENEMU!" dengan QR WhatsApp setelah 72 jam tanpa sentuhan, kode buka dari tombol, jejak gerak, tetap tampil saat baterai habis
  - wajah layar: kartu, QRIS, atau waktu ditampilkan saat tidur; kartu dan QRIS tidak digambar ulang tiap tick
- `web/tools.js` (acuan) dan `firmware/src/tools.cpp` (port), penyimpanan `/tools.bin`, perintah serial `ALAT`, `SET`, `QR`, `BUKU`, `TEMAN`, `TANGGAL`, `HILANG`
- Meja KIN bagian **Saku**: formulir kartu nama, QRIS (baca dari gambar bila browser mendukung), mode hilang, kota dan zona waktu, orang dekat, tanggal penting, rak buku, link stiker NFC, dan pratinjau layar yang memakai kode simulator
- **KIN Kartu** (`docs/13-edisi-kartu.md`): casing `hardware/case/kin_kartu.scad` dengan slot kartu, lubang gantungan kunci, dan STL; env firmware `kin-kartu`; `hardware/bom/bom-kartu.csv`
- Tes `tests/tools.test.mjs` dan `firmware/test/test_tools` dengan vektor dari `scripts/gen-tools-vectors.mjs`; CI membangun `kin-kartu`
- **KIN Saku**, edisi tanpa solder: `docs/12-edisi-saku.md` (daftar belanja dengan link toko, tata letak breadboard, daftar kabel, perakitan, kalibrasi, perkiraan daya) dan `hardware/bom/bom-saku.csv`
- Casing parametrik `hardware/case/kin_saku.scad` (62 × 100 × 36 mm) dan STL: badan, tutup, tutup tombol, kupon uji
- Env firmware `kin-saku` (`-DKIN_EDITION_SAKU`): deteksi USB lewat pin 5V, ambang baterai untuk papan ekspansi, pull-up tombol internal ditahan selama deep sleep, status "baterai sedang diisi", kolom `edition` di `INFO`
- CI membangun `kin-saku` dan merender STL Saku
- Daftar belanja S1 dengan harga dan link toko Tokopedia (2 Desember 2026), bagian "Perlu solder?" di panduan perakitan
- **Panduan rakit KIN Kartu** (`docs/15-rakit-kartu.md`): cek barang datang, alat, cetak, modifikasi tiap modul, templat 1:1, 38 kabel berkode dengan panjangnya, tiga kelompok solder dengan uji di antaranya, tujuh render langkah, dan tabel masalah. Gambar dibuat oleh `scripts/gambar-rakit-kartu.py` (SVG) dan `scripts/render-langkah-kartu.py` (render OpenSCAD, `part="step"` baru di `kin_kartu.scad`)

### Diubah
- Tombol C di layar rumah membuka Saku. Tanya KIN pindah ke menu Temani.
- Buffer perintah serial 96 → 360 karakter (cukup untuk isi QRIS)

### Diperbaiki
- Jam yang belum pernah disetel (detik 0) sekarang dianggap tidak valid
- Daftar belanja KIN Kartu: link toko Tokopedia untuk semua komponen yang bisa dicek. Contoh kartu pelacak sebelumnya (TNW TG03, Rp95 ribu) ternyata tag bulat yang tidak muat di slot; diganti pelacak berbentuk kartu (±Rp174 ribu). Kabel 30 AWG jadi 3 m (semua kabel ±1,85 m). Total jadi ±Rp291.700, atau ±Rp485 ribu dengan pelacak dan stiker NFC
- Casing KIN Kartu disesuaikan dengan modul yang benar-benar dijual, sekarang **98 × 66 × 12 mm** (sebelumnya 98 × 60 × 11):
  - RTC PCF8563 di toko yang dipilih ternyata papan panjang ±43 × 18 mm dan TP4056 ±29 mm. Tata letak baru: tombol di bawah layar, PCF8563 memanjang di tengah, TP4056 dan ADXL345 di bawah
  - tombol dulu tertekan 0,4 mm terus-menerus dan tidak punya ruang untuk kaki dan kabel. Sekarang flens tutup tombol 0,6 mm dengan celah 0,1 mm, baki 6,2 mm, dan tutup baki punya bantalan yang menahan punggung tombol. Pull-up 100 kΩ direbahkan di samping soket
  - slot kartu 2,8 mm (cukup untuk pelacak ≤2 mm + satu kartu), pasak tidak lagi menonjol keluar badan, dinding lubang pasak ≥0,6 mm
  - `kin_kartu.scad` sekarang memeriksa sendiri setiap render: modul yang bertabrakan, keluar baki, terlalu tinggi, zona komponen kecil yang terlalu sempit, slot, pasak, sekrup, USB-C, dan tuas sakelar (SS12D00G3)
  - gambar panduan, tabel kabel (total ±2,3 m), dan render `docs/gambar/kartu-*.png` dibuat ulang; render ringkasan sekarang juga dari `scripts/render-langkah-kartu.py`

## [s1-0.1.0] · 2026-12-02

Rilis pertama KIN S1, edisi rakit sendiri.

### Ditambahkan
- Mesin dunia deterministik v1 (`web/world.js` dan `firmware/src/world.cpp`) dengan skrip determinisme bersama (digest `1880201507`)
- Firmware ESP32-C3: deep sleep, tick 15 menit, partial refresh e-paper, tiga tombol, ADXL345 untuk gerak dan ketukan, PCF8563, LittleFS dengan snapshot dan log kejadian, Soul Link lewat ESP-NOW, perintah serial
- Simulator web yang piksel-sama dengan firmware
- Meja KIN: setel jam, ambil jurnal, simpan cadangan, selftest lewat Web Serial
- Casing parametrik OpenSCAD dan STL: muka depan, tutup, tutup tombol, kupon uji
- Dokumen 01–11, daftar bahan CSV, peta pin, diagram pengawatan
- GitHub Actions: build firmware, tes native, tes dunia, render STL, GitHub Pages

### Diketahui
- Belum ada unit fisik yang dirakit. Angka daya masih perkiraan.
- Memulihkan dari cadangan ke perangkat baru belum tersedia (direncanakan di S1.1).
