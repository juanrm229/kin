# 04 · Pemakaian

## Di rapat

Letakkan SIMAK di meja dengan muka (tulisan SIMAK) menghadap ke atas dan sisi panjang menghadap peserta. Nyalakan sakelar. Selesai.

| Tombol | Saat merekam | Saat diam |
|---|---|---|
| Ketuk | tandai **penting** | mulai merekam sekarang |
| Ketuk 2× | tandai **tugas** | mulai merekam sekarang |
| Tahan 1,5 s | jeda privasi nyala/mati | jeda privasi nyala/mati |
| Tahan 4 s | simpan dan tidur | tidur |

Ketuk setelah hal penting diucapkan. Pendamping mengambil kalimat yang sedang atau baru saja diucapkan.

| LED | Arti |
|---|---|
| Menyala tetap | merekam |
| Kedip singkat tiap 4 s | mendengar, belum merekam |
| Dua kedip tiap 2 s | jeda privasi |
| Kedip ganda terang | tanda tersimpan |
| Bernapas pelan | tersambung ke komputer (flashdisk) |
| Kedip cepat terus | kartu SD bermasalah |
| Tiga kedip lalu mati | baterai habis |

### Perintah suara

Diucapkan biasa saja di tengah rapat. Ditangkap dari transkrip, jadi tidak perlu menunggu bunyi atau lampu.

| Ucapan | Menjadi |
|---|---|
| "Halo, saya Budi", "nama saya Rina" | nama pembicara (5 menit pertama) |
| "Simak, catat: ...", "catat ini", "ini penting" | poin penting |
| "Tolong Rina kirim proposalnya Jumat" | tugas · pemilik Rina · tenggat Jumat |
| "Saya yang urus pengiriman hari Senin" | tugas · pemilik si pembicara · tenggat hari Senin |
| "Simak, tugas: ...", "jangan lupa ...", "action item" | tugas |
| "Kita putuskan ...", "sepakat", "deal ya", "oke kita pakai ..." | keputusan |
| "Belum pasti", "nanti kita cek lagi" | pertanyaan terbuka |

## Di laptop

Sekali saja:

```powershell
cd simak\pendamping
pip install -r requirements.txt
```

`faster-whisper` mengunduh model saat pertama dipakai (±500 MB untuk `small`). Setelah itu semua berjalan tanpa internet.

Setiap selesai rapat, colokkan SIMAK lalu:

```powershell
python -m simak impor --buka
```

Perintah ini mencari drive SIMAK, menyalin rekaman baru ke `~/SIMAK`, menyetel jam perangkat, mentranskrip, lalu membuka laporan di browser.

| Perintah | Guna |
|---|---|
| `python -m simak demo --buka` | rapat tiruan, tanpa perangkat |
| `python -m simak impor E:\ --hapus` | impor dari drive tertentu, hapus dari perangkat setelah tersalin utuh |
| `python -m simak proses rekaman.wav` | proses satu berkas WAV (juga WAV mono dari perekam lain) |
| `python -m simak nama R00007 S1=Budi S3=Andi` | ganti nama pembicara, laporan dibuat ulang tanpa transkrip ulang |
| `python -m simak tugas` | semua tugas yang belum selesai |
| `python -m simak selesai R00007#2` | tandai tugas selesai |
| `python -m simak cari "vendor"` | cari di semua transkrip |
| `python -m simak tanya "berapa anggaran iklan yang disepakati?"` | tanya Claude tentang semua rapat |

Opsi proses: `--model medium` (lebih tepat, lebih lambat), `--tanpa-ai` (jangan kirim apa pun ke Claude), `--kepekaan rendah|sedang|tinggi`. Pustaka ada di `~\SIMAK`. Untuk lokasi lain, taruh `--pustaka` sebelum perintahnya (`python -m simak --pustaka D:\Rapat impor`) atau pakai variabel `SIMAK_PUSTAKA`.

### Ringkasan dengan Claude

Kalau `anthropic` terpasang dan ada kredensial (`ANTHROPIC_API_KEY` atau `ant auth login`), notulen dibuat oleh Claude Opus 5.5: judul, ringkasan, poin, keputusan, tugas dengan pemilik dan tenggat, dan pertanyaan terbuka, masing-masing dengan menit sumbernya. Yang dikirim hanya teks transkrip dan tanda. Audio tidak pernah dikirim. Permintaan memakai `fallbacks: "default"`, jadi bila model utama menolak, API mencoba model cadangan.

Tanpa kunci API, atau dengan `--tanpa-ai`, notulen disusun dari perintah suara dan tanda tombol saja.

### Isi folder rapat

```
~/SIMAK/rapat/2026-12-03_1400_R00007/
  laporan.html     buka di browser: klik waktu mana pun untuk memutar audio dari situ
  catatan.md       tempel ke WhatsApp, Notion, email
  data.json        semua hasil analisis
  transkrip.json   hasil Whisper (disimpan supaya tidak mentranskrip ulang)
  audio.wav        salinan rekaman
```

Centang tugas di `laporan.html` diingat oleh browser. `simak selesai` mencatatnya di pustaka supaya tidak muncul lagi di rapat berikutnya.

## simak.txt

Ada di akar drive SIMAK. Dibuat otomatis saat pertama menyala.

| Kunci | Bawaan | Arti |
|---|---|---|
| `mode` | `otomatis` | `manual` = hanya merekam bila tombol diketuk |
| `kepekaan` | `sedang` | `rendah` di ruang bising, `tinggi` untuk suara pelan |
| `penguatan` | `24` | dB, kelipatan 6 dari 0 sampai 30 |
| `diam_berhenti` | `120` | detik tanpa bicara sebelum berkas ditutup |
| `tidur_setelah` | `120` | menit tanpa suara sebelum tidur (0 = tidak pernah) |
| `jarak_mm` | `59` | jarak lubang mikrofon. Ukur di casingmu |
| `tukar_kanal` | `0` | 1 bila kiri dan kanan tertukar |
| `led` | `30` | kecerahan LED rekam, 5–100. Tidak bisa 0 |

## Perintah serial

Untuk pengembang, lewat `pio device monitor` (115200):

| Perintah | Guna |
|---|---|
| `INFO` | versi, keadaan, jam, baterai, ukuran kartu |
| `TIME 1764750000` | setel jam (epoch UTC) |
| `REC` / `STOP` | mulai / hentikan rekaman |
| `MARK` | tandai penting |

## Format berkas perangkat

`REKAMAN/R00007.wav`: PCM 16 bit, 16 kHz, stereo (kiri = mik A, kanan = mik B).

`REKAMAN/R00007.jsonl`: satu peristiwa per baris.

```json
{"v":1,"jenis":"mulai","epoch":1764741600,"waktu_pasti":true,"fs":16000,"kanal":2,"jarak_mm":59,"tukar":false,"penguatan":24,"fw":"simak-0.1.0","bat":3.98,"pemicu":"suara"}
{"jenis":"tanda","s":312.48,"k":"penting"}
{"jenis":"jeda","s":601.20}
{"jenis":"lanjut","s":601.20,"dur":95.3}
{"jenis":"selesai","s":3542.10,"alasan":"hening","hilang":0,"bat":3.81}
```

`s` adalah detik di dalam berkas audio. `hilang` adalah jumlah bingkai 20 ms yang dibuang karena kartu SD terlalu lambat. Seharusnya selalu 0.
