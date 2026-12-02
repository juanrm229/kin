# 11 · Keselamatan

KIN memakai baterai lithium polymer (LiPo) yang dibawa di dalam tas setiap hari. LiPo aman kalau diperlakukan dengan benar, tapi bisa panas, menggembung, atau terbakar kalau dihubung-singkat, tertusuk, atau diisi berlebihan. **Baca seluruh halaman ini sebelum merakit.**

## Baterai

- **Wajib pakai baterai dengan PCM** (papan proteksi kecil di ujung baterai). TP4056 versi "with protection" menambah lapis kedua. Jangan pernah memakai baterai tanpa proteksi.
- **Jangan menyolder langsung ke badan sel.** Solder hanya ke kabel baterai.
- **Potong kabel satu per satu.** Memotong kabel merah dan hitam sekaligus dengan tang menghubung-singkat baterai.
- **Isolasi semua ujung kabel** dengan heat shrink atau kapton sebelum menyambung.
- **Jangan menusuk, menekuk, atau menjepit** baterai. Pastikan tidak ada sekrup, kaki komponen, atau tepi tajam yang menekan baterai di dalam casing. Rusuk di tutup dan busa tipis ada untuk itu.
- **Arus isi 255 mA** (R_PROG 4,7 kΩ). Jangan memakai R_PROG bawaan (1 A) untuk baterai 500 mAh.

## Tanda bahaya: hentikan pemakaian

- Baterai **menggembung** (tutup casing terdorong atau tidak rata)
- Casing terasa **panas** saat diisi (hangat sedikit masih wajar)
- Bau manis atau bau kimia
- Baterai pernah jatuh keras atau tertusuk

Kalau salah satu terjadi: cabut USB, matikan sakelar, letakkan KIN di permukaan yang tidak mudah terbakar (lantai keramik, wadah logam) jauh dari barang lain, dan jangan dibuka selama beberapa jam. Buang baterai di tempat pengumpulan baterai bekas, **bukan** di tempat sampah biasa.

## Saat mengisi daya

- Isi di permukaan keras, bukan di kasur, sofa, atau di dalam tas.
- Pakai adaptor USB yang wajar (5 V). KIN hanya mengambil ±300 mA.
- Jangan mengisi di bawah 0 °C atau di atas 45 °C (misalnya di dashboard mobil yang terjemur).
- Jangan ditinggal mengisi semalaman pada beberapa kali pengisian pertama, sampai kamu yakin rakitannya benar.

## Saat merakit

- Kerjakan di meja yang tidak mudah terbakar, dengan ventilasi untuk asap solder.
- Sambungkan baterai **paling akhir**, setelah semua pengecekan di [04-pengawatan.md](04-pengawatan.md#cek-sebelum-menyambung-baterai) lolos.
- Lepas baterai sebelum menyolder ulang apa pun.
- Simpan sel cadangan dengan ujung kabel terisolasi, di wadah tertutup.

## Radio

Soul Link memakai ESP-NOW di 2,4 GHz dengan daya 2 dBm (±1,6 mW), jauh di bawah batas perangkat jarak pendek. Radio hanya menyala paling lama 20 detik saat kamu memilih Soul Link.

## Anak-anak

KIN berisi baterai dan bagian kecil (tutup tombol, sekrup). Tidak cocok untuk anak di bawah 8 tahun tanpa pengawasan.

## Bukan produk bersertifikat

KIN S1 adalah proyek rakit sendiri yang terbuka. Perangkat ini tidak bersertifikat SNI, SDPPI, CE, atau FCC. Kamu yang merakit bertanggung jawab atas rakitanmu sendiri. Kalau ingin menjual unit jadi, pelajari dulu aturan sertifikasi perangkat elektronik dan radio di negaramu.
