# Catatan perubahan

Format mengikuti [Keep a Changelog](https://keepachangelog.com/id-ID/1.1.0/). Versi firmware ditulis sebagai `s1-MAJOR.MINOR.PATCH`.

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
