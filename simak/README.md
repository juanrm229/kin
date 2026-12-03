<div align="center">

<img src="docs/gambar/simak-depan.png" alt="SIMAK dari depan, seukuran kartu ATM" width="320">

# SIMAK

**Perekam rapat yang mendengar sendiri, tahu siapa bicara, dan pulang membawa notulen.**

±Rp330 ribu · ESP32-S3 · dua mikrofon MEMS · 86 × 54 × 11 mm · ±12 jam mendengar per isi daya

[Coba demo](#coba-tanpa-merakit) · [Konsep](docs/01-konsep.md) · [Belanja](docs/02-belanja.md) · [Rakit](docs/03-perakitan.md) · [Pakai](docs/04-pemakaian.md) · [Etika](docs/05-etika.md)

</div>

---

## Apa ini

Letakkan SIMAK di meja. Begitu orang mulai bicara, ia merekam, termasuk satu detik sebelum kata pertama. Selesai rapat, colokkan ke laptop. Satu perintah menyalin rekaman, mentranskrip di laptopmu sendiri, dan menyusun laporan:

- **Siapa bicara kapan.** Dua mikrofon berjarak 59 mm mengukur dari arah mana suara datang. Orang yang duduk searah dibedakan dari tinggi nadanya. Tanpa model AI berat dan tanpa internet.
- **Nama otomatis.** "Halo, saya Budi" di awal rapat membuat pembicara S1 bernama Budi.
- **Perintah suara tanpa kata pemicu.** "Simak, catat: anggaran maksimal 15 juta", "Tolong Rina kirim proposalnya Jumat", "Oke, kita putuskan tanggal 27". Semua ditangkap dari transkrip, jadi perangkat tidak perlu mengenali kata pemicu.
- **Satu tombol.** Ketuk untuk *penting*, ketuk dua kali untuk *tugas*, tahan untuk *jeda privasi*.
- **Notulen.** Ringkasan, keputusan, tugas dengan pemilik dan tenggat, pertanyaan terbuka. Dibuat Claude bila kamu punya kunci API, atau dibuat tanpa internet dari perintah suara dan tanda tombol.
- **Tugas tidak tercecer.** Laporan rapat berikutnya memuat tugas dari rapat sebelumnya yang belum dicentang.
- **Pelatih rapat.** Keseimbangan bicara, siapa memotong siapa, monolog terpanjang, kata pengisi ("eh", "anu", "kayak"), dan peta posisi duduk.
- **Cari dan tanya.** `simak cari "harga"` di semua rapat, atau `simak tanya "kapan kita sepakat soal vendor?"`.

Tanpa aplikasi HP, tanpa akun, tanpa langganan. Saat dicolok, SIMAK tampil sebagai flashdisk. Pengaturannya cukup satu berkas teks di dalamnya.

<img src="docs/gambar/laporan-demo.png" alt="Laporan rapat SIMAK: ringkasan, tugas, linimasa pembicara, dinamika" width="720">

## Coba tanpa merakit

Pendamping (Python) punya rapat tiruan: tiga suara sintetis dari tiga arah, dua di antaranya searah.

```bash
cd simak/pendamping
pip install numpy
python -m simak demo --buka
```

Laporannya terbuka di browser: linimasa siapa bicara, tugas, keputusan, dinamika, dan transkrip yang bisa diklik untuk memutar audio.

## Bagaimana bekerja

```
 ┌──────── SIMAK (perangkat) ────────┐          ┌────────────── laptop ──────────────┐
 │ 2× INMP441 ─I2S→ ESP32-S3          │   USB    │ python -m simak impor               │
 │   VAD 20 ms, cincin 1 s            │ ───────→ │   arah suara (GCC-PHAT) + nada      │
 │   WAV stereo 16 kHz → microSD      │ flashdisk│   → siapa bicara kapan              │
 │   tombol → tanda di .jsonl         │          │   Whisper lokal → transkrip         │
 │   LED rekam selalu menyala         │          │   perintah suara, statistik         │
 └────────────────────────────────────┘          │   Claude (opsional) → notulen       │
                                                 │   → laporan.html, catatan.md        │
                                                 └─────────────────────────────────────┘
```

Perangkatnya sengaja bodoh: mendengar, merekam, menandai. Semua kepintaran ada di laptop, tempat komputasinya gratis dan bisa diperbarui tanpa membongkar casing.

## Daftar belanja singkat

| Komponen | Perkiraan |
|---|---:|
| ESP32-S3 SuperMini | Rp90.000 |
| 2× mikrofon INMP441 | Rp79.000 |
| Modul microSD mini + kartu 32 GB | Rp63.000 |
| TP4056 Type-C + LiPo 603040 600 mAh | Rp51.500 |
| Tombol, sakelar, LED, dioda, resistor, kabel, sekrup, busa | Rp22.000 |
| Cetak casing PETG (jasa) | Rp25.000 |
| **Total (sebelum ongkir)** | **±Rp330.500** |

Rincian, kata kunci, dan catatan tiap komponen: [docs/02-belanja.md](docs/02-belanja.md) · CSV: [hardware/bom.csv](hardware/bom.csv)

## Merakit

<img src="docs/gambar/simak-dalam.png" alt="Bagian dalam SIMAK" width="420"> <img src="docs/gambar/simak-urai.png" alt="Gambar urai SIMAK" width="300">

1. Ukur modul yang datang, sesuaikan [`hardware/simak.scad`](hardware/simak.scad), cetak kupon uji
2. Flash firmware: `cd firmware && pio run -t upload`
3. Uji di meja dengan kabel jumper: rekam, dengar, cek arah
4. Solder ±60 titik sesuai [peta pin](docs/03-perakitan.md#peta-pin)
5. Tempel modul, tutup, tulis `jarak_mm` di `simak.txt`

Perlu solder: **ya**, semuanya through-hole atau pad besar. Panduan lengkap: [docs/03-perakitan.md](docs/03-perakitan.md)

## Isi folder

```
docs/          konsep, belanja, perakitan, pemakaian, etika
firmware/      PlatformIO, ESP32-S3 Arduino: I2S, VAD, WAV, USB flashdisk
  test/        tes VAD (sama persis dengan versi Python) dan tombol
hardware/      simak.scad (casing parametrik), STL, bom.csv, render.py
pendamping/    Python: impor, arah suara, pembicara, transkrip, perintah, statistik, laporan
  tests/       20 tes, termasuk rapat tiruan ujung ke ujung
```

## Status

| Bagian | Status |
|---|---|
| Firmware | terkompilasi tanpa peringatan (RAM 37%, flash 32%) · **belum diuji di perangkat** |
| VAD | satu aturan bilangan bulat di Python dan C++, dikunci digest yang sama |
| Pendamping | 20 tes lulus · pemisahan pembicara >97% tepat pada rapat tiruan · belum diuji pada rekaman sungguhan |
| Casing | STL dirender, cek tabrakan lolos · ukuran modul belum diukur dari barang · belum dicetak |
| Harga | perkiraan dari pencarian 3 Desember 2026, belum dicek per toko |
| Daya | perkiraan ±45 mA saat mendengar · belum diukur |

Arah suara dan pemisahan pembicara diuji pada suara sintetis yang bersih. Ruang rapat sungguhan punya gema, AC, dan orang yang bicara bersamaan, jadi angka >97% itu batas atas, bukan janji.

## Lisensi

Mengikuti repo KIN: kode MIT, desain casing dan dokumen CC BY 4.0.
