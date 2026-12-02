# Catatan perubahan

Format mengikuti [Keep a Changelog](https://keepachangelog.com/id-ID/1.1.0/). Versi firmware ditulis sebagai `s1-MAJOR.MINOR.PATCH`.

## [Belum dirilis]

### Ditambahkan
- **KIN Saku**, edisi tanpa solder: `docs/12-edisi-saku.md` (daftar belanja dengan link toko, tata letak breadboard, daftar kabel, perakitan, kalibrasi, perkiraan daya) dan `hardware/bom/bom-saku.csv`
- Casing parametrik `hardware/case/kin_saku.scad` (62 × 100 × 36 mm) dan STL: badan, tutup, tutup tombol, kupon uji
- Env firmware `kin-saku` (`-DKIN_EDITION_SAKU`): deteksi USB lewat pin 5V, ambang baterai untuk papan ekspansi, pull-up tombol internal ditahan selama deep sleep, status "baterai sedang diisi", kolom `edition` di `INFO`
- CI membangun `kin-saku` dan merender STL Saku
- Daftar belanja S1 dengan harga dan link toko Tokopedia (2 Desember 2026), bagian "Perlu solder?" di panduan perakitan

### Diperbaiki
- Jam yang belum pernah disetel (detik 0) sekarang dianggap tidak valid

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
