# 01 · Konsep KIN S1

> Satu penghuni kecil di balik kaca e-paper.

KIN adalah gantungan tas seukuran kerikil pipih (46 × 72 × 19 mm). Di dalamnya ada sebuah kamar kecil dan penghuninya. Layar e-paper menampilkan kamar itu terus-menerus, siang dan malam, tanpa menyedot baterai.

S1 adalah **edisi rakit sendiri**. Ada juga [**KIN Saku**](12-edisi-saku.md), edisi tanpa solder yang lebih besar dengan isi yang sama. Semua bahannya modul yang dijual bebas di toko daring Indonesia, dan modal satu unit sekitar **Rp345 ribu** sebelum ongkir (±Rp370 ribu dengan ongkir).

## Masalah yang ingin diselesaikan

Peliharaan digital lama dibuat supaya kamu merasa bersalah. Kalau dilupakan, ia lapar, sakit, lalu mati. Orang akhirnya berhenti memakainya karena setiap kali dibuka yang muncul justru tagihan.

KIN dibangun dari arah sebaliknya:

| Peliharaan digital lama | KIN |
|---|---|
| Mati atau sakit kalau diabaikan | Tidak bisa mati. Meter hangat dan istirahat hanya mewarnai harinya. |
| Absen dihukum | Absen menjadi cerita. Pergi lebih dari 36 jam, KIN berpetualang sendiri. |
| Layar mati, harus dibuka dulu | E-paper selalu menampilkan kamar. Cukup dilirik. |
| Ingatan tak terbatas, jadi tidak berarti | Buku harian cuma 12 halaman, yang lama terlepas. Museum 22 benda tidak pernah hilang. |
| Butuh aplikasi, akun, internet | Tanpa internet, tanpa akun. Aplikasi pendamping (Meja KIN) cukup dibuka di Chrome. |

## Tiga prinsip

1. **Kehadiran memberi warna, absen memberi cerita.** Tidak ada hukuman. Ritual memberi benda museum, sedangkan kepergian memberi temuan dan surat yang menunggu di meja.
2. **Ingatan yang dikurasi.** KIN hanya ingat 12 halaman terakhir, jadi tiap halaman berharga. Benda museum ingat hari, asal-usul, dan berapa kali kamu memegangnya. Benda yang 30 hari tidak dibuka mulai berdebu.
3. **Langit yang sama.** Jam, siang dan malam, hujan, dan musim hujan (November sampai Mei) mengikuti dunia nyata di tempatmu.

## Yang bisa dilakukan

- **Temani**: empat ritual, yaitu seduh teh, duduk bersama, jalan sebentar, dan tidurkan. Ritual pertama tiap hari bisa menjadi benda museum.
- **Arsip**: buku harian, museum, surat, dan kapsul waktu.
- **Tanya**: empat pertanyaan. Jawabannya berubah sesuai hidup yang sudah dijalani KIN.
- **Jalan bersama**: sensor gerak menghitung menit kamu membawanya berjalan, dengan paling banyak dua temuan sehari.
- **Soul Link**: ketukkan dua KIN. Mereka bertukar titipan lewat ESP-NOW dari jarak beberapa sentimeter.
- **Surat dua arah**: setiap tiga hari ada surat. Balasanmu (hangat, riang, atau tenang) mengubah nada surat berikutnya.
- **Kapsul waktu**: titipkan satu kalimat untuk dirimu 30 hari lagi.
- **Pindah rumah**: seed dan log kejadian bisa dicadangkan lewat Meja KIN, lalu seluruh hidup KIN disusun ulang di perangkat baru.

## Kenapa ini "jenius" untuk Rp350 ribu

- **Satu angka + satu log = seluruh hidup.** Dunia KIN deterministik. Seed 32-bit ditambah daftar tindakan 8 byte per kejadian sudah cukup untuk menyusun ulang semuanya, sehingga cadangan sebuah hidup cuma beberapa kilobyte. Simulator web, tes di komputer, dan firmware menjalankan aturan yang sama persis, dan perangkat bisa membuktikannya sendiri lewat perintah `SELFTEST`.
- **E-paper + deep sleep.** ESP32-C3 hampir selalu tidur dan bangun tiap 15 menit untuk menggeser harinya. Perkiraan daya rata-rata sekitar 170 µA, jadi satu kali isi daya cukup untuk sekitar 2 sampai 3 bulan.
- **Tanpa PCB khusus.** Semua modul dihubungkan dengan kabel tipis. Hanya satu potong PCB lubang kecil untuk tombol dan regulator.
- **Casing parametrik.** Ukuran casing diatur lewat angka di OpenSCAD, jadi bisa disesuaikan kalau modul yang kamu beli sedikit berbeda.

## Batasan yang disengaja

- Layar hitam-putih 200 × 200. Seni kamar dibuat dalam grid 100 × 62 lalu diperbesar dua kali, sehingga tetap tajam dan cepat di-refresh sebagian.
- Tidak ada Wi-Fi, notifikasi, atau cloud. Radio hanya menyala saat Soul Link, dengan daya 2 dBm.
- Teks memakai font bawaan 5×7 dan ASCII saja, supaya simulator dan perangkat menampilkan piksel yang sama.

## Status

| Bagian | Status |
|---|---|
| Firmware | Terkompilasi untuk ESP32-C3 tanpa peringatan. Belum diuji di unit fisik. |
| Logika dunia | 11 tes di komputer lulus. Kesamaan dengan firmware dicek oleh tes native di CI dan `SELFTEST` di perangkat. |
| Casing | STL manifold untuk keempat bagian. Belum dicetak. Cetak kupon uji dulu. |
| Daya | Masih perkiraan dari datasheet, belum diukur. Lihat [08-daya.md](08-daya.md). |

Lanjut ke [02 · Daftar belanja](02-daftar-belanja.md).
