# 10 · Roadmap

## S1 · edisi rakit sendiri (sekarang)

- [x] Firmware lengkap: dunia, layar, tombol, gerak, Soul Link, serial
- [x] Simulator web yang piksel-sama dengan perangkat
- [x] Meja KIN: setel jam, jurnal, cadangan lewat Web Serial
- [x] Casing parametrik dan STL
- [x] Dokumen rakit, pengawatan, daya, keselamatan
- [ ] Unit fisik pertama dirakit dan diuji
- [ ] Arus tidur dan masa baterai diukur, lalu [08-daya.md](08-daya.md) diperbarui
- [ ] Foto rakitan nyata menggantikan render

## S1.1 · perbaikan dari laporan rakit

- [ ] **Pulihkan dari cadangan** di Meja KIN: kirim seed + log ke perangkat baru (perintah `RESTORE`)
- [ ] Susun ulang hidup dari `DUMP` di simulator web ("putar ulang hidup KIN-mu")
- [ ] Pengukuran baterai yang lebih halus (kurva per sel)
- [ ] Mode hemat malam: tick 30 menit pukul 00:00–05:00
- [ ] Penanda pengisian di layar saat USB tersambung

## S2 · PCB sendiri (target ±Rp250 ribu per unit pada 20 unit)

Satu PCB 40 × 60 mm yang menggabungkan semua modul:

- ESP32-C3 modul (ESP32-C3-MINI-1) langsung di PCB
- LIS2DH12 menggantikan ADXL345 (±6 µA, setengah ukuran)
- Pengisi baterai dan regulator di papan, tanpa LDO yang bocor
- Konektor FPC e-paper langsung, tanpa papan WeAct
- Tombol samping, casing lebih tipis (±14 mm)
- Target arus tidur < 15 µA, jadi masa baterai ±6 bulan

## Ide yang ditampung

Ide di sini belum tentu dikerjakan. Diskusikan lewat issue "Ide fitur".

- Musim lain: kemarau panjang, musim buah, lebaran
- Benda museum lebih banyak lewat "paket kamar" yang bisa di-flash
- Tamu tetap: Soul Link yang sama tiga kali membuat teman itu punya kursi sendiri di kamar
- Bahasa lain (font tetap ASCII)
- Layar 2,13 in untuk kamar yang lebih lebar

## Yang sengaja tidak akan dibuat

- Notifikasi ke ponsel, akun, atau cloud
- Hukuman karena ditinggal
- Pembelian di dalam perangkat
