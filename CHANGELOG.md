# Catatan perubahan

Format mengikuti [Keep a Changelog](https://keepachangelog.com/id-ID/1.1.0/). Versi firmware ditulis sebagai `s1-MAJOR.MINOR.PATCH`.

## [Belum dirilis]

### Ditambahkan
- **Alat Saku** di semua edisi (`docs/14-saku-alat.md`), tombol C di layar rumah:
  - kartu nama dan QRIS di layar, dengan encoder QR sendiri (versi 1–10) yang dicek oleh pembaca independen (`scripts/check-qr.mjs`)
  - jadwal sholat (sudut Kemenag, ihtiyat 2 menit), tanggal Hijriah dengan koreksi, pasaran Jawa, tanggal penting, info Ramadan
  - pelacak buku: halaman, beruntun, laju, perkiraan selesai, statistik 14 hari; buku selesai tampil di meja kamar
  - Lingkar: Sapa hari ini, Makna malam ini, Jalan kagum, Syal KIN, Temu (tukar kartu nama lewat ESP-NOW), Kenalan
  - mode hilang: tanda "HALO, PENEMU!" dengan QR WhatsApp setelah 72 jam tanpa sentuhan, kode buka dari tombol, jejak gerak, tetap tampil saat baterai habis
  - wajah layar: kartu, QRIS, atau waktu ditampilkan saat tidur; kartu dan QRIS tidak digambar ulang tiap tick
- `web/tools.js` (acuan) dan `firmware/src/tools.cpp` (port), penyimpanan `/tools.bin`, perintah serial `ALAT`, `SET`, `QR`, `BUKU`, `TEMAN`, `TANGGAL`, `HILANG`
- Meja KIN bagian **Saku**: formulir kartu nama, QRIS (baca dari gambar bila browser mendukung), mode hilang, kota dan zona waktu, orang dekat, tanggal penting, rak buku, link stiker NFC, dan pratinjau layar yang memakai kode simulator
- **KIN Kartu** (`docs/13-edisi-kartu.md`): casing `hardware/case/kin_kartu.scad` 98 × 60 × 11 mm dengan slot kartu, lubang gantungan kunci, dan STL; env firmware `kin-kartu`; `hardware/bom/bom-kartu.csv`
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
