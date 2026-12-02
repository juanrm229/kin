# 07 · Dunia KIN

Dokumen ini menjelaskan aturan hidup KIN dalam bahasa biasa. Sumber kebenarannya adalah [`web/world.js`](../web/world.js), dan [`firmware/src/world.cpp`](../firmware/src/world.cpp) menjalankan aturan yang sama persis.

## Prinsip determinisme

Seluruh hidup KIN ditentukan oleh tiga hal:

1. **seed**: satu angka 32-bit acak saat lahir
2. **kelahiran**: menit lahir
3. **log kejadian**: daftar tindakan pemilik beserta waktunya

Tidak ada `random()` di dalam dunia. Setiap "kebetulan" (apakah hari ini hujan, apakah ada mimpi, surat mana yang datang) dihitung dari `mix(seed, hari, salt)`, yaitu hash bilangan bulat 32-bit yang sama di JavaScript dan C++. Karena itu:

- simulator web, tes di komputer, dan perangkat menghasilkan hidup yang identik
- cadangan sebuah hidup hanya berisi seed, kelahiran, dan log (beberapa KB)
- perangkat bisa membuktikan dirinya sama dengan acuan lewat perintah `SELFTEST`

### Satuan waktu

Waktu dihitung dalam **menit sejak 1 Januari 2026 00:00 waktu lokal pemilik**. Hari ke-`D` adalah `floor(t / 1440)`. KIN tidak mengenal zona waktu; Meja KIN menyetel jam ke waktu lokal komputer.

### Pagi

Setiap pagi pukul **06:00** dunia "berganti hari". Saat KIN bangun setelah lama tidur, semua pagi yang terlewat diputar ulang satu per satu (paling banyak 60 hari terakhir), jadi tidak ada hari yang hilang meski KIN baru dilirik seminggu kemudian.

## Meter

| Meter | Rentang | Turun | Naik |
|---|---|---|---|
| Hangat | 0–5 | 1 setiap 6 jam | Seduh teh → 5. Jalan sebentar +1 |
| Istirahat | 0–5 | 1 setiap 6 jam | Duduk +2, jalan sebentar +1, tidurkan → 5, jalan bersama +1 |

Meter **tidak pernah** membuat KIN sakit atau mati. Meter hanya mengubah suasana kamar dan kalimat status.

## Ritual (Temani)

| Ritual | Efek | Benda museum |
|---|---|---|
| Seduh teh | hangat → 5 | cangkir enamel, sendok seng, toples gula |
| Duduk bersama | istirahat +2 | bangku pendek, bantal tambal, selimut kotak |
| Jalan sebentar | hangat +1, istirahat +1 | daun ketapang, batu licin, ranting bercabang |
| Tidurkan | istirahat → 5 | lentera kecil, bintang kertas, jam pasir |

- Tidurkan hanya bisa antara pukul 19:00 dan 05:00. Di luar itu KIN menjawab: "Belum mengantuk. Matahari masih tinggi."
- Ritual **pertama** dari tiap jenis setiap hari punya peluang 2/3 memberi benda baru dari kelompoknya. Ritual pertama sepanjang hidup selalu memberi benda.

## Museum

22 benda, masing-masing dengan catatan pendek. Setiap benda menyimpan:

- **hari** benda itu datang
- **asal**: ritual, jalan bersama, temuan, musim, atau titipan
- **berapa kali dipegang** (dibuka di Arsip → Museum)
- **kapan terakhir dipegang**: lebih dari 30 hari tidak dipegang membuatnya **berdebu**. Membukanya lagi membersihkannya.

Benda museum tidak pernah hilang, meski catatan buku hariannya sudah terlepas.

### Kamar yang tumbuh

| Jumlah benda | Perubahan kamar |
|---:|---|
| 3 | rak muncul di dinding |
| 6 | loteng dan tangga muncul |
| 10 | tanaman tumbuh di jendela |

## Buku harian

Hanya **12 halaman**. Saat halaman ke-13 ditulis, yang paling lama terlepas, dan KIN mencatat berapa banyak yang sudah terlepas. Jenis catatan:

| Jenis | Kapan |
|---|---|
| Pindahan | saat lahir |
| Museum | benda baru dari ritual |
| Mimpi | pagi hari; pasti kalau ada benda yang datang kemarin, selain itu peluang 1/2 |
| Surat | setiap hari ke-`D` yang habis dibagi 3 |
| Kepulangan | interaksi pertama setelah pergi ≥ 36 jam |
| Jalan bersama | setiap 30 menit gerakan dalam sehari (paling banyak 2) |
| Soul Link | bertemu KIN lain |
| Musim | hujan pertama di musim hujan |
| Kapsul waktu | kapsul terbuka setelah 30 hari |

## Surat dua arah

Surat datang setiap tiga hari dan menunggu dibalas (tanda `[*]` di beranda). Balasan:

| Balasan | Nada |
|---|---|
| "Aku juga kangen." | hangat |
| "Ceritakan yang lucu." | riang |
| "Pelan-pelan saja." | tenang |

Nada yang paling sering kamu pilih menentukan kalimat tambahan di surat berikutnya. Surat juga menyebut benda favorit, yaitu benda yang paling sering kamu pegang.

## Pergi dan pulang

Kalau tidak ada interaksi selama **36 jam**, KIN dianggap ditinggal pergi. Selama itu, setiap pagi:

- peluang 1/2 menemukan benda dari kelompok *temuan* (kancing kayu, kunci kecil, amplop tanpa nama)
- peluang 1/3 menulis surat yang belum sempat dikirim (paling banyak 9)

Saat kamu kembali, catatan *Kepulangan* menceritakan berapa hari kamu pergi, benda yang ditemukan, dan surat di meja. Tidak ada hukuman: meter memang turun, tapi naik lagi dengan satu ritual.

## Jalan bersama

ADXL345 menghitung menit KIN dibawa bergerak (minimal 2 menit per sesi). Setiap kelipatan 30 menit dalam sehari memberi satu temuan dari kelompok *gerak* (tiket dermaga, kerang pucat, peta lipat), paling banyak dua temuan sehari. Hitungan menit diulang setiap hari baru.

## Langit yang sama

- **Siang dan malam** mengikuti jam: malam (22:00–05:00) KIN tidur dan lampu menyala.
- **Hujan**: peluang 60% per hari di musim hujan (November–Mei), 22% di musim kemarau.
- **Musim hujan pertama**: hari hujan pertama setiap musim memberi *payung kecil* (sekali saja) dan catatan *Musim*.

## Soul Link

Dua KIN yang diketukkan bertukar paket 16 byte: `"KIN1"`, seed, nama, titipan hari ini, hari, dan penanda ketukan. Titipan hari ini dipilih dari kelompok *titipan* (perahu kertas, bulu camar, kartu pos senja) berdasarkan `mix(seed, hari)`. Sebaliknya, KIN menitipkan benda yang **terakhir kamu pegang** untuk kamar temannya. Satu Soul Link per hari.

## Kapsul waktu

Pilih satu dari tiga kalimat. Kapsul terbuka tepat 30 hari kemudian sebagai catatan di buku harian. Hanya satu kapsul aktif dalam satu waktu.

## Tanya KIN

| Pertanyaan | Jawaban bergantung pada |
|---|---|
| Di mana rumah? | ritual yang paling sering dilakukan |
| Apa yang paling diingat? | benda yang paling sering dipegang, beserta jumlahnya |
| Kamu takut lupa? | jumlah halaman yang sudah terlepas |
| Kalau aku pergi lama? | selalu menenangkan |

## Nama

Nama ditentukan oleh `seed mod 16`: Laut, Senja, Kabut, Rimba, Pasir, Bulan, Embun, Ombak, Tanjung, Teluk, Ilalang, Gerimis, Pelangi, Damar, Kenari, Sagu.

## Log kejadian

Setiap tindakan pemilik dicatat di `/log.bin` sebagai 8 byte:

| Byte | Isi |
|---|---|
| 0–3 | `t`, menit (u32 little-endian) |
| 4 | `op` |
| 5 | `arg` |
| 6–7 | CRC16 dari byte 0–5 |

| op | Nama | arg |
|---:|---|---|
| 0 | POKE | 0 (tombol ditekan tanpa tindakan khusus) |
| 1 | RITUAL | 0–3 |
| 2 | MOVE | menit gerakan (maks 255) |
| 3 | LINK | nama teman (4 bit bawah) dan titipan − 19 (4 bit atas) |
| 4 | OPEN | indeks benda museum |
| 5 | REPLY | indeks halaman (4 bit bawah) dan nada (4 bit atas) |
| 6 | CAPSULE | indeks kalimat |
| 7 | ASK | indeks pertanyaan |

Perintah `DUMP` mengeluarkan seed, kelahiran, nama, lalu setiap catatan sebagai heksadesimal. Untuk menyusun ulang: buat dunia baru dengan seed dan kelahiran yang sama, lalu jalankan setiap tindakan pada waktunya.

## Skrip determinisme

`TEST_SCRIPT` di `world.js` adalah 16 tindakan selama ±42 hari yang menyentuh semua aturan: ritual, jalan bersama, Soul Link, membuka benda, kapsul, membalas surat, bertanya, pergi lama, dan tidurkan di siang hari. Seed `0x12345678`, lahir 2 Desember 2026 07:12. Digest akhirnya harus **1880201507** di:

- `node --test tests/world.test.mjs`
- `pio test -e native`
- perintah `SELFTEST` di perangkat

Kalau kamu mengubah aturan, digest akan berubah. Itu memang disengaja, karena perubahan aturan harus disadari. Ikuti langkah di [05-firmware.md](05-firmware.md#mengubah-aturan-dunia).
