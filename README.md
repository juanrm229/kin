<div align="center">

<img src="docs/gambar/casing-depan.png" alt="KIN S1, gantungan tas dengan layar e-paper" width="280">

# KIN S1

**Satu penghuni kecil di balik kaca e-paper.**

Gantungan tas open source yang menyimpan sebuah kamar dan penghuninya.<br>
Ia tidak bisa mati karena diabaikan. Saat kamu sibuk, ia mengumpulkan cerita.

±Rp350 ribu · ESP32-C3 · e-paper 1,54" · 46 × 72 × 19 mm · ±2–3 bulan per isi daya

[Simulator](web/index.html) · [Rakit](docs/03-perakitan.md) · [Daftar belanja](docs/02-daftar-belanja.md) · [Casing](hardware/case) · [Meja KIN](web/meja/index.html)

</div>

---

## Apa ini

Peliharaan digital lama sakit atau mati kalau dilupakan, lalu orang berhenti memakainya. KIN dibangun dari arah sebaliknya: **kehadiranmu memberi warna pada harinya, dan ketidakhadiranmu menjadi cerita.**

- **Ritual kecil.** Seduh teh, duduk, jalan, tidurkan. Ritual pertama setiap hari bisa menjadi benda museum.
- **Museum 22 benda.** Tiap benda ingat hari, asal-usul, dan berapa kali kamu memegangnya. Yang lama tidak dipegang mulai berdebu.
- **Buku harian 12 halaman.** Yang lama terlepas, jadi setiap halaman berharga.
- **Surat dua arah.** Tiap tiga hari ada surat. Balasanmu mengubah nada surat berikutnya.
- **Pergi pun menjadi cerita.** Tinggalkan lebih dari 36 jam, KIN berpetualang dan menyimpan temuan untukmu.
- **Jalan bersama.** Sensor gerak menghitung menit kamu membawanya berjalan.
- **Soul Link.** Ketukkan dua KIN, mereka bertukar titipan lewat ESP-NOW.
- **Langit yang sama.** Jam, siang-malam, hujan, dan musim hujan mengikuti dunia nyata.
- **Kapsul waktu.** Satu kalimat untuk dirimu 30 hari lagi.

Tanpa internet, tanpa akun, tanpa aplikasi wajib.

## Coba dulu tanpa merakit

Simulator di [`web/index.html`](web/index.html) menjalankan logika dan gambar yang **sama persis** dengan firmware, piksel demi piksel. Jalankan server statis apa saja dari akar repo:

```bash
npx serve .            # atau: python -m http.server
# buka http://localhost:3000/web/
```

Kalau repo ini dipasang di GitHub Pages (workflow `pages.yml`), simulator langsung bisa dibuka di `https://<user>.github.io/<repo>/`.

## Daftar belanja singkat

| Komponen | Harga |
|---|---:|
| ESP32-C3 SuperMini | Rp21.000 |
| E-paper 1,54" 200×200 SSD1681 | Rp121.000 |
| ADXL345 + PCF8563 | Rp44.200 |
| TP4056 + LiPo 500 mAh + MCP1700 | Rp90.400 |
| Tombol, sakelar, pasif, PCB lubang, kabel, sekrup, tali, kapton | Rp38.500 |
| Cetak casing PETG (jasa) | Rp30.000 |
| **Total (sebelum ongkir)** | **±Rp345.100** |

Harga komponen utama dicek di Tokopedia pada 2 Desember 2026. Link toko, rincian, dan kata kunci pencarian: [docs/02-daftar-belanja.md](docs/02-daftar-belanja.md) · CSV: [hardware/bom/bom.csv](hardware/bom/bom.csv)

## Merakit

1. Cetak [kupon uji](hardware/case/stl/kin_s1_coupon.stl) untuk mengecek ukuran
2. Siapkan modul: ganti R_PROG TP4056 ke 4,7 kΩ, lepas LED
3. Flash firmware dan uji layar
4. Solder sesuai [peta pin](docs/04-pengawatan.md), lalu uji di meja
5. Masukkan ke casing
6. Setel jam di Meja KIN

Perlu solder: **ya**, ±70 titik yang kebanyakan through-hole dan mudah. Satu resistor SMD di TP4056 adalah bagian tersulit, dan bisa minta tolong tukang servis HP. Lihat [Perlu solder?](docs/03-perakitan.md#perlu-solder)

### Tidak mau menyolder? Rakit KIN Saku

**KIN Saku** adalah edisi tanpa solder. Semua modul dibeli dengan header terpasang, lalu disambung dengan kabel jumper dan breadboard mini. ESP32-C3 duduk di papan ekspansi yang sudah punya soket baterai dan pengisi. Fiturnya sama, badannya lebih besar (62 × 100 × 36 mm), baterai 1000 mAh tahan ±4–5 bulan, dan modalnya ±Rp330 ribu.

<img src="docs/gambar/saku-urai.png" alt="Gambar urai KIN Saku" width="280">

Panduan, daftar belanja, dan tata letak kabel: [docs/12-edisi-saku.md](docs/12-edisi-saku.md) · firmware: `pio run -e kin-saku -t upload`

### Mau setipis dompet? Rakit KIN Kartu

**KIN Kartu** adalah S1 yang ditata ulang menjadi 98 × 66 × 12 mm: modul berjajar dalam baki 6,2 mm, slot untuk 3 kartu (atau kartu pelacak + 1 kartu) di belakang, dan lubang gantungan kunci. Pengawatannya sama dengan S1, baterainya LiPo 250 mAh (±1–1,5 bulan), modalnya ±Rp292 ribu (+±Rp174 ribu untuk kartu pelacak opsional). Kalau tertinggal, layarnya berubah menjadi tanda "HALO, PENEMU!" dengan QR WhatsApp, dan tanda itu tetap terbaca walau baterai habis.

<img src="docs/gambar/kartu-depan.png" alt="KIN Kartu dari depan" width="280"> <img src="docs/gambar/kartu-urai.png" alt="Gambar urai KIN Kartu" width="240">

Panduan: [docs/13-edisi-kartu.md](docs/13-edisi-kartu.md) · rakit langkah demi langkah dengan gambar: [docs/15-rakit-kartu.md](docs/15-rakit-kartu.md) · firmware: `pio run -e kin-kartu -t upload`

### Tidak mau menyolder tapi mau seukuran kartu? KIN Kartu Waveshare

**KIN Kartu Waveshare** memakai papan jadi Waveshare ESP32-S3-ePaper-1.54 (ESP32-S3, e-paper 1,54", RTC, pengisi, baterai) yang dipindah ke casing cetak seukuran kartu ATM: **85,6 × 54 × 12,1 mm**, ruang baterai sampai ±1000 mAh, tanpa solder sama sekali. Casingnya dirancang dari model 3D resmi papan itu. Modal ±Rp500 ribu untuk papan, ditambah cetak dan 4 sekrup. Firmware KIN untuk papan ini belum ada.

<img src="docs/gambar/waveshare-depan.png" alt="KIN Kartu Waveshare dari depan" width="280"> <img src="docs/gambar/waveshare-urai.png" alt="Gambar urai KIN Kartu Waveshare" width="240">

Panduan: [docs/16-edisi-waveshare.md](docs/16-edisi-waveshare.md)

### Alat Saku, di semua edisi

Tekan **C (SAKU)** di layar rumah: **kartu nama** dengan QR, **QRIS**-mu sendiri, **jadwal sholat**, tanggal Hijriah dan pasaran Jawa, **pelacak buku** (halaman, beruntun, laju; buku yang selesai muncul di meja kamar KIN), **Lingkar** (sapa satu orang sehari, pertanyaan makna malam, jalan kagum, syal yang dirajut dari hari-harimu, tukar kartu dengan KIN lain), dan **mode hilang**. Layar e-paper bisa menampilkan kartu nama atau QRIS sambil tidur. Isi semuanya lewat Meja KIN. Panduan: [docs/14-saku-alat.md](docs/14-saku-alat.md)

Panduan lengkap: [docs/03-perakitan.md](docs/03-perakitan.md)

```bash
cd firmware
pio run -e kin-s1 -t upload
```

<table><tr>
<td><img src="docs/gambar/casing-dalam.png" alt="Bagian dalam casing"></td>
<td><img src="docs/gambar/casing-urai.png" alt="Gambar urai casing dan modul"></td>
<td><img src="docs/gambar/casing-belakang.png" alt="Tutup belakang casing"></td>
</tr></table>

## Produk saudara: SIMAK, perekam rapat

<img src="simak/docs/gambar/simak-depan.png" alt="SIMAK, perekam rapat seukuran kartu ATM" width="280">

**SIMAK** ada di folder [`simak/`](simak/): perekam rapat seukuran kartu ATM (±Rp330 ribu, ESP32-S3, dua mikrofon). Ia mulai merekam sendiri saat orang bicara, mengenali siapa bicara dari arah suara dan nada, menangkap perintah suara seperti "Tolong Rina kirim proposalnya Jumat", lalu menyusun notulen, tugas, dan statistik rapat di laptopmu. Tanpa aplikasi, tanpa akun, tanpa langganan. Coba tanpa merakit: `cd simak/pendamping && python -m simak demo --buka`. Panduan: [simak/README.md](simak/README.md)

## Isi repo

```
docs/            dokumen: konsep, belanja, rakit, pengawatan, firmware, casing, dunia, daya, uji
firmware/        PlatformIO, ESP32-C3 Arduino
hardware/
  bom/           daftar bahan CSV
  case/          kin_case.scad (S1), kin_saku.scad (Saku), kin_kartu.scad (Kartu), kin_waveshare.scad + STL siap cetak
  wiring/        peta pin CSV + diagram SVG
web/             simulator + halaman produk (GitHub Pages)
  meja/          Meja KIN: setel jam, jurnal, cadangan, isian Saku lewat Web Serial
  world.js       mesin dunia acuan (firmware menyalin aturannya)
  tools.js       alat Saku acuan: kalender, sholat, QR, buku, Lingkar, mode hilang
tests/           tes determinisme dunia dan alat Saku
scripts/         render STL, cek QR, vektor tes firmware
simak/           SIMAK, perekam rapat: firmware, casing, pendamping Python, dokumen
```

## Dokumen

| | |
|---|---|
| [01 · Konsep](docs/01-konsep.md) | kenapa KIN, prinsip, batasan |
| [02 · Daftar belanja](docs/02-daftar-belanja.md) | komponen, harga, kata kunci |
| [03 · Perakitan](docs/03-perakitan.md) | langkah demi langkah |
| [04 · Pengawatan](docs/04-pengawatan.md) | peta pin, jalur daya, modifikasi modul |
| [05 · Firmware](docs/05-firmware.md) | build, struktur, siklus tidur, perintah serial |
| [06 · Casing](docs/06-casing.md) | setelan cetak, parameter, urutan pasang |
| [07 · Dunia KIN](docs/07-dunia-kin.md) | aturan hidup, log kejadian, determinisme |
| [08 · Daya](docs/08-daya.md) | anggaran arus dan cara mengukur |
| [09 · Pengujian](docs/09-pengujian.md) | daftar uji meja dan pemakaian |
| [10 · Roadmap](docs/10-roadmap.md) | S1.1, S2 dengan PCB sendiri |
| [11 · Keselamatan](docs/11-keselamatan.md) | LiPo, pengisian, radio |
| [12 · Edisi Saku](docs/12-edisi-saku.md) | versi tanpa solder: jumper, breadboard, papan ekspansi |
| [13 · Edisi Kartu](docs/13-edisi-kartu.md) | versi setipis dompet: slot kartu, gantungan kunci, lapisan "kalau hilang" |
| [14 · Alat Saku](docs/14-saku-alat.md) | kartu nama, QRIS, sholat dan kalender, buku, Lingkar, mode hilang |
| [15 · Rakit Kartu](docs/15-rakit-kartu.md) | panduan rakit KIN Kartu langkah demi langkah dengan gambar |
| [16 · Edisi Kartu Waveshare](docs/16-edisi-waveshare.md) | seukuran kartu ATM tanpa solder, dari papan Waveshare yang sudah jadi |

## Satu hidup, tiga tempat

Dunia KIN deterministik. Satu seed 32-bit ditambah log tindakan 8 byte per kejadian cukup untuk menyusun ulang seluruh hidupnya. Aturan yang sama berjalan di:

- `web/world.js`: acuan, dipakai simulator
- `firmware/src/world.cpp`: perangkat
- `tests/`: tes yang mengunci keduanya ke digest `1880201507`

Perangkat bisa membuktikan dirinya sama dengan acuan lewat perintah serial `SELFTEST`.

## Status

| Bagian | Status |
|---|---|
| Firmware | terkompilasi tanpa peringatan · belum diuji di unit fisik |
| Mesin dunia | 11 tes lulus · kesamaan C++ dicek di CI |
| Alat Saku | 7 tes Node lulus · QR dicek dengan pembaca independen · kesamaan C++ dicek di CI |
| Casing | STL manifold · belum dicetak |
| Daya | perkiraan datasheet ±170 µA · belum diukur |

Unit fisik pertama sedang ditunggu. Kalau kamu merakit, kirim **Laporan rakit** lewat Issues. Itu bantuan paling berharga untuk proyek ini.

## Lisensi

- Kode (firmware, web, skrip, tes): [MIT](LICENSE)
- Desain casing dan dokumen: [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/deed.id)
- Font 5×7 di `web/font5x7.js` berasal dari Adafruit GFX Library (BSD)

Lihat [CONTRIBUTING.md](CONTRIBUTING.md) untuk ikut membangun.
