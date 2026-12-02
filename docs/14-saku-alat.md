# 14 · Alat Saku

> Hal-hal berguna yang tinggal di sebelah kamar KIN: kartu nama, QRIS, jadwal sholat dan kalender, pelacak buku, Lingkar, dan mode hilang.

Alat Saku ada di semua edisi (S1, Saku, Kartu) dan di [simulator](../web/). Tekan **C (SAKU)** di layar rumah.

Alat-alat ini **terpisah dari dunia KIN.** Mereka tidak mengubah museum, buku harian, log kejadian, atau digest selftest. Datanya disimpan di `/tools.bin` (±4 KB) dan tidak ikut terhapus oleh `RESET YA`.

## Isi menu Saku

| Menu | Isi |
|---|---|
| Kartu nama | nama, satu baris tentangmu, WhatsApp, IG, dan QR yang membuka chat atau link pilihanmu |
| QRIS | QRIS milikmu, digambar ulang sebesar mungkin |
| Waktu & sholat | hari, pasaran Jawa, tanggal Masehi dan Hijriah, tujuh waktu sholat, hitung mundur, tanggal penting, waktu berbuka di bulan Ramadan |
| Buku | rak berisi sampai 6 buku, halaman, persen, beruntun, laju, perkiraan selesai, dan statistik 14 hari |
| Lingkar | Sapa hari ini, Makna malam ini, Jalan kagum, Syal KIN, Temu, Kenalan |
| Mode hilang | penjelasan dan tombol untuk memasang tanda sekarang |
| Wajah layar | apa yang tampil saat KIN tidur: Kamar, Kartu, QRIS, atau Waktu |

Di layar Kartu, QRIS, dan Waktu, tombol **B (PASANG)** menjadikannya wajah layar. Tekan B lagi (LEPAS) untuk kembali ke kamar.

## Wajah layar

E-paper tidak butuh daya untuk mempertahankan gambar. Jadi KIN bisa tidur sambil tetap menampilkan kartu nama atau QRIS. Orang tinggal memindai, tanpa membuka ponsel atau aplikasi.

- **Kartu** dan **QRIS** tidak digambar ulang setiap 15 menit, karena isinya tetap. Baterai lebih awet.
- **Waktu** digambar ulang setiap 15 menit supaya sholat berikutnya dan hitung mundurnya tetap benar.
- Dunia KIN tetap berjalan di belakang. Begitu tombol ditekan, kamar muncul lagi seperti biasa.

## Kartu nama dan QRIS

Isi lewat [Meja KIN](../web/meja/) bagian **4. Saku**. Pratinjau di sana digambar dengan kode yang sama dengan perangkat.

- **QR kartu** memakai link pilihanmu (portofolio, Linktree). Kalau dikosongkan, KIN memakai link `wa.me` dari nomormu, atau link IG.
- **QRIS**: pilih gambar QRIS dari aplikasi bank atau e-wallet. Chrome di Android dan macOS bisa membacanya langsung. Di Windows, pindai QRIS dengan aplikasi pemindai di ponsel, lalu tempel teksnya. KIN menggambar ulang kode yang **persis sama**, jadi uang tetap masuk ke rekeningmu. Tidak ada uang yang lewat KIN.
- Hanya karakter ASCII yang tampil. Huruf beraksen diubah otomatis di Meja KIN.
- Encoder QR ditulis sendiri (versi 1–10, koreksi galat M atau L) dan diuji dengan pembaca QR independen (`node scripts/check-qr.mjs`).

## Waktu, sholat, dan kalender

- **Pasaran Jawa** dihitung dari 17 Agustus 1945 (Jumat Legi).
- **Hijriah** memakai kalender aritmetika. Penetapan resmi Kemenag lewat sidang isbat bisa berbeda satu hari. Sesuaikan dengan **Koreksi Hijriah** (−2 sampai +2 hari) di Meja KIN.
- **Jadwal sholat** memakai rumus astronomi PrayTimes dengan sudut Kemenag RI: Subuh −20°, Isya −18°, Ashar bayangan 1×, plus ihtiyat 2 menit. Imsak 10 menit sebelum Subuh. Ini **perkiraan**. Cocokkan dengan jadwal resmi di daerahmu, dan jangan dipakai sebagai satu-satunya acuan.
- **Tanggal penting** (maks. 4): ulang tahun, wisuda, tenggat. Tanda `*` di Meja KIN berarti berulang setiap tahun. Yang terdekat muncul di layar Waktu.
- Di bulan Ramadan, layar Waktu menampilkan hari puasa ke berapa dan jam berbuka.

## Buku

- Pilih buku, lalu **+1 halaman**, **+10 halaman**, atau **Tandai selesai**. Halaman juga bisa disetel langsung di Meja KIN.
- **Beruntun** dihitung sampai hari ini, atau sampai kemarin kalau hari ini belum membaca. Membaca satu halaman pun sudah cukup.
- **Laju** adalah rata-rata halaman per hari baca dalam 7 hari terakhir. Perkiraan selesai = sisa halaman ÷ laju.
- Buku yang kamu selesaikan **muncul bertumpuk di meja kamar KIN** (sampai empat). KIN ikut "membacanya".

## Lingkar: hubungan dan makna

WHO menyebut kesepian sebagai masalah kesehatan masyarakat. Laporan Komisi Hubungan Sosial WHO (Juni 2025) mencatat sekitar **1 dari 6 orang** di dunia merasa kesepian, dan kesepian dikaitkan dengan sekitar **871.000 kematian per tahun**. Kelompok yang paling kesepian justru anak muda usia 13–29.

Lingkar tidak mencoba menjadi media sosial. Ia memperlakukan hubungan seperti olahraga: latihan kecil, satu kali sehari, yang hasilnya terlihat.

| Alat | Apa yang dilakukan | Dasarnya |
|---|---|---|
| **Sapa hari ini** | Satu ajakan sapa per hari. Kalau kamu mengisi orang-orang dekat di Meja KIN, KIN memilih satu nama dan mendahulukan yang paling lama tidak kamu hubungi. Kalau belum, ajakannya untuk "ikatan lemah": penjual langganan, satpam, tetangga. "Ganti orang" memilih nama lain. | Sandstrom & Dunn (2014): orang merasa lebih bahagia dan lebih terhubung pada hari mereka berinteraksi dengan lebih banyak kenalan, bukan hanya sahabat. Epley & Schroeder (2014): orang yang mengobrol dengan orang asing di perjalanan merasa lebih senang, padahal mereka memperkirakan sebaliknya. Kumar & Epley (2018): kita meremehkan betapa senangnya orang menerima ucapan terima kasih. |
| **Makna malam ini** | Satu pertanyaan malam, tiga pilihan jawaban: *aku memberi sesuatu*, *aku menikmati sesuatu*, *aku bertahan dengan baik*. Hitungannya dijumlah. | Viktor Frankl, *Man's Search for Meaning*: makna ditemukan lewat apa yang kita berikan, apa yang kita alami dan siapa yang kita temui, dan sikap kita terhadap hal yang tidak bisa diubah. |
| **Jalan kagum** | Satu ajakan untuk mencari hal yang membuat kagum saat berjalan. | Sturm dkk. (2020, *Emotion*): lansia yang berjalan 15 menit seminggu sambil mencari rasa kagum selama 8 minggu melaporkan lebih banyak rasa senang dan emosi prososial (syukur, welas asih). |
| **Syal KIN** | Setiap sapa, temu, makna, dan hari membaca menjadi satu baris rajutan di syal KIN, dengan pola berbeda untuk tiap jenis. | Kemajuan yang terlihat membuat kebiasaan kecil lebih mudah dipertahankan. Syal tidak pernah menghukum hari yang kosong. |
| **Temu** | Ketukkan dua KIN (keduanya membuka Temu). Kartu nama kalian bertukar lewat ESP-NOW, termasuk buku yang sedang dibaca, lalu tersimpan di **Kenalan**. | Obrolan pertama lebih mudah kalau ada bahan: "Kamu juga baca itu?" |

Semua ajakan dipilih secara deterministik dari seed KIN dan tanggal, jadi simulator dan perangkat memberi ajakan yang sama pada hari yang sama.

> Lingkar bukan terapi. Kalau kamu merasa sangat sendirian atau terpikir untuk menyakiti diri, hubungi orang yang kamu percaya atau layanan kesehatan jiwa. Di Indonesia, hubungi 119 ext 8.

## Mode hilang

1. Isi WhatsApp atau IG, pesan untuk penemu, kode buka, dan batas jam di Meja KIN.
2. Kalau tidak ada tombol yang ditekan selama batas itu (bawaan 72 jam), KIN memasang tanda **"HALO, PENEMU!"**: nama, kontak, QR WhatsApp dengan pesan "saya menemukan KIN milikmu", dan pesanmu. Bisa juga dipasang manual lewat **Saku → Mode hilang**.
3. Selama mode hilang, tombol tidak membuka menu. Tombol dipakai untuk mengetik kode buka.
4. Setiap kali KIN dipindahkan, waktunya dicatat (maks. 8, jeda minimal 30 menit).
5. Setelah kode benar, KIN menyapa "Selamat datang kembali" dan menceritakan kapan saja ia dipindahkan.
6. Kalau baterai habis saat mode hilang, tandanya tetap di layar. Kalau baterai habis saat tidak hilang, layar "KIN tertidur" ikut menampilkan nama dan kontakmu.

Batas 0 jam mematikan mode hilang otomatis. Mode hilang tidak pernah aktif kalau WA dan IG kosong. Lihat juga lapisan tambahan (stiker NFC, kartu pelacak) di [13 · Edisi Kartu](13-edisi-kartu.md#kalau-tertinggal-atau-hilang).

## Perintah serial

Meja KIN memakai perintah ini. Bisa juga diketik langsung di kotak perintahnya.

| Perintah | Contoh |
|---|---|
| `ALAT` | satu baris JSON berisi semua isian, buku, orang, tanggal, kenalan, dan hitungan syal |
| `SET <kunci> <isi>` | `SET NAMA Rina Kartika`, `SET WA 0812-3456-7890`, `SET KUNCI ABCB`, `SET HILANG_JAM 72`, `SET LAT -6.2088`, `SET TZ 7`, `SET HIJRI -1`, `SET WAJAH KARTU` |
| `QR KARTU <isi>` / `QR QRIS <isi>` | kosongkan isinya untuk menghapus |
| `BUKU TAMBAH <halaman> <judul>` | `BUKU TAMBAH 379 Laut Bercerita` |
| `BUKU <i> HAL <n>` / `BUKU <i> HAPUS` | `BUKU 0 HAL 120` |
| `TEMAN <i> <nama>` / `TEMAN JUMLAH <n>` | riwayat sapa tetap tersimpan selama namanya sama |
| `TANGGAL <i> <YYYY-MM-DD> <T\|Y> <nama>` / `TANGGAL JUMLAH <n>` | `TANGGAL 0 1970-12-14 Y Ultah Ibu` (Y = tiap tahun) |
| `HILANG YA` / `HILANG TIDAK` | pasang atau lepas tanda hilang |
| `ALAT KOSONG YA` | hapus semua isian Saku (dunia KIN tidak tersentuh) |

## Untuk pengembang

- Logika: [`web/tools.js`](../web/tools.js) adalah acuan, [`firmware/src/tools.cpp`](../firmware/src/tools.cpp) adalah port C++-nya. Penyimpanan dan perintah serial ada di [`firmware/src/toolstore.cpp`](../firmware/src/toolstore.cpp).
- Kalau `tools.js` berubah, jalankan `node scripts/gen-tools-vectors.mjs`. `tests/tools.test.mjs` gagal kalau `firmware/test/test_tools/vectors.h` tidak diperbarui, dan `pio test -e native` membandingkan C++ dengan nilai itu di CI.
- Format `/tools.bin` punya `TOOLS_VERSION`. Kalau struktur `State` berubah, naikkan versinya. File lama akan diabaikan dan isian kembali ke bawaan.

## Sumber

- WHO Commission on Social Connection, *From loneliness to social connection* (30 Juni 2025). [who.int](https://www.who.int/news/item/30-06-2025-social-connection-linked-to-improved-heath-and-reduced-risk-of-early-death)
- Sandstrom, G. M., & Dunn, E. W. (2014). Social interactions and well-being: The surprising power of weak ties. *Personality and Social Psychology Bulletin*, 40(7), 910–922.
- Epley, N., & Schroeder, J. (2014). Mistakenly seeking solitude. *Journal of Experimental Psychology: General*, 143(5), 1980–1999.
- Kumar, A., & Epley, N. (2018). Undervaluing gratitude. *Psychological Science*, 29(9), 1423–1435.
- Sturm, V. E., dkk. (2020/2022). Big smile, small self: Awe walks promote prosocial positive emotions in older adults. *Emotion*, 22(5). [PubMed](https://pubmed.ncbi.nlm.nih.gov/32955293/)
- Frankl, V. E. (1946). *Man's Search for Meaning*.
- Hitungan waktu sholat: PrayTimes.org. Kriteria Kemenag RI untuk sudut Subuh dan Isya.
