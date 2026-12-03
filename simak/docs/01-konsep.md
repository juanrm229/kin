# 01 · Konsep

## Masalah

Notulen rapat jarang ada. Kalau ada, isinya ditulis satu orang yang jadi tidak ikut berpikir. Perekam AI komersial menyelesaikan ini, tapi harganya jutaan rupiah, audionya dikirim ke server, dan fitur terbaiknya butuh langganan bulanan.

SIMAK mengambil arah sebaliknya: **perangkat semurah mungkin, kepintaran di laptop yang sudah kamu punya.**

## Prinsip

1. **Perangkat hanya mendengar, merekam, menandai.** Tidak ada AI di ESP32. Semua analisis berjalan di laptop, jadi bisa diperbaiki dan ditambah lewat `git pull` tanpa membongkar casing.
2. **Data tetap milikmu.** Audio tidak pernah meninggalkan laptop. Transkrip dibuat Whisper secara lokal. Ringkasan Claude bersifat opsional: hanya teks transkrip yang dikirim, dan bisa dimatikan dengan `--tanpa-ai`.
3. **Tanpa aplikasi, tanpa akun.** Colok, maka SIMAK tampil sebagai flashdisk. Pengaturan ada di `simak.txt`. Jam disetel otomatis saat impor.
4. **Terlihat oleh semua orang.** LED merah selalu menyala saat merekam dan tidak bisa dimatikan. Lihat [05 · Etika](05-etika.md).
5. **Jujur soal batas.** Dua mikrofon tidak bisa membedakan depan dan belakang. Suara yang tumpang tindih tetap dicatat sebagai satu orang. Dokumen ini menyebut batasnya di tempat yang relevan.

## Fitur dan triknya

| Fitur | Cara murahnya |
|---|---|
| Mulai merekam sendiri | VAD bilangan bulat 20 ms di ESP32. Energi diukur dari selisih sampel, jadi dengung AC dan ketukan meja tertekan. Butuh 300 ms bicara berturut-turut, jadi pintu dibanting tidak memicu. |
| Kata pertama tidak terpotong | Cincin 1 detik di RAM. Saat terpicu, isi cincin ditulis lebih dulu. |
| Siapa bicara | GCC-PHAT antara dua mikrofon berjarak 59 mm. Selisih waktunya paling besar ±172 µs (±2,75 sampel), diinterpolasi 8× lewat zero-padding. Histogram arah, satu puncak = satu tempat duduk. |
| Dua orang searah | Tinggi nada (autokorelasi). Satu arah yang nadanya terbelah ≥5 semiton dipecah menjadi dua orang. |
| Nama pembicara | "Saya Budi", "nama saya Rina", "aku Sari" di 5 menit pertama. Nama yang diklaim dua orang diabaikan. |
| Perintah suara | Dibaca dari transkrip setelah rapat. Biaya perangkat nol, dan tetap tertangkap walau diucapkan sambil lalu. |
| Tombol penting/tugas | Waktu ketukan ditulis ke `.jsonl`. Pendamping mengambil ucapan yang sedang berlangsung atau baru selesai. |
| Jeda privasi | Tahan tombol 1,5 s. Audio berhenti ditulis, lama jedanya dicatat. |
| Tahan listrik putus | Header WAV diperbarui tiap 5 detik. Baterai habis = paling banyak 5 detik hilang. |
| Tidak tersendat | `loop()` membaca I2S dan tidak pernah menyentuh kartu SD. Penulisan lewat antrean 64 KB ke task di core lain. |
| Tugas lintas rapat | Pendamping menyimpan semua rapat. Tugas yang belum dicentang muncul di laporan berikutnya. |
| Pelatih rapat | Statistik dari giliran bicara: bagian waktu, memotong (mulai <120 ms setelah suara terakhir orang lain), monolog, kata pengisi, hening. |

## Dibanding perekam AI komersial

| | Perekam AI komersial | SIMAK |
|---|---|---|
| Harga | jutaan rupiah, sering ditambah langganan | ±Rp330 ribu, tanpa langganan |
| Audio | diunggah ke server | tetap di laptop |
| Transkrip | server penyedia | Whisper di laptop |
| Siapa bicara | model suara di server | arah suara + nada, di laptop |
| Ukuran | sebesar koin | sebesar kartu ATM, 11 mm |
| Baterai | ±8 jam merekam | ±12 jam mendengar (perkiraan) |
| Aplikasi | wajib | tidak ada, flashdisk + Python |
| Kualitas audio | dirancang pabrik | modul hobi, belum diukur |

SIMAK kalah ukuran dan kenyamanan. SIMAK menang harga, privasi, dan kebebasan mengubah apa saja.

## Batasan

- **Depan dan belakang.** Dua mikrofon dalam satu garis hanya mengukur sudut terhadap garis itu. Orang di seberang meja pada posisi cermin terdengar dari arah yang sama. Nada suara membantu memisahkan, tapi dua orang dengan nada mirip di posisi cermin akan tergabung. Letakkan SIMAK dengan sisi panjangnya menghadap peserta. Rapat di meja bundar paling baik bila SIMAK di tepi, bukan di tengah.
- **Bicara bersamaan.** Satu bingkai hanya diberi satu pembicara.
- **Rapat daring.** Suara dari speaker laptop datang dari satu arah, jadi semua peserta daring menjadi satu "orang".
- **Kantong baju.** Kain meredam suara dan arah menjadi kacau. SIMAK dirancang untuk meja.
- **Whisper bisa salah dengar.** Nama orang dan istilah teknis paling sering keliru. Model `medium` lebih tepat daripada `small` tetapi lebih lambat.
- **Tidur berarti tuli.** Setelah `tidur_setelah` menit tanpa suara, SIMAK tidur untuk menghemat baterai. Ketuk tombol untuk membangunkan.

## Arah berikutnya

- PCB sendiri seukuran koin dengan 3 mikrofon dalam segitiga (arah 360°, depan-belakang terbedakan)
- Getar halus untuk "kamu sudah bicara 3 menit"
- Pendamping di HP lewat Web Serial atau USB OTG
- Sematan suara (speaker embedding) opsional untuk mengenali orang yang sama antar rapat
