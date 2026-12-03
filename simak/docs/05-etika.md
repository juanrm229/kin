# 05 · Etika merekam

SIMAK dibuat untuk rapat yang kamu ikuti, dengan sepengetahuan semua orang di ruangan. Bukan untuk menyadap.

## Yang dibangun ke perangkat

- **LED merah selalu menyala saat merekam.** Kecerahannya bisa diatur, tapi tidak bisa dimatikan. Firmware menolak `led=0`.
- **Jeda privasi** dengan menahan tombol 1,5 detik. Audio berhenti ditulis, dan laporan menandai bagian yang dijeda.
- **Tidak ada radio.** WiFi dan Bluetooth tidak dinyalakan. Rekaman hanya bisa diambil lewat kabel.
- **Audio tetap di laptopmu.** Transkrip dibuat lokal. Ringkasan Claude bersifat opsional, hanya mengirim teks, dan bisa dimatikan dengan `--tanpa-ai`.

## Kebiasaan yang disarankan

1. **Umumkan di awal.** "Rapat ini direkam untuk notulen, lampu merah itu tandanya." Sekalian jadi perkenalan nama untuk SIMAK.
2. **Tawarkan jeda.** Hal pribadi atau rahasia: tahan tombol, lalu lanjutkan.
3. **Bagikan hasilnya.** Kirim `catatan.md` ke semua peserta. Rekaman yang dibagikan terasa adil. Rekaman yang disimpan sendiri terasa seperti mata-mata.
4. **Hapus yang tidak perlu.** Setelah notulen dicek, `audio.wav` boleh dihapus. `data.json` dan `catatan.md` tetap berguna tanpa audio.
5. **Jangan dibiarkan menyala di ruangan yang kamu tinggalkan.**

## Soal hukum

Bukan nasihat hukum. Di Indonesia, suara yang bisa dikenali termasuk data pribadi menurut UU No. 27 Tahun 2022 tentang Pelindungan Data Pribadi, dan merekam pembicaraan orang lain secara diam-diam dapat bersinggungan dengan ketentuan penyadapan dalam UU ITE. Aturan kantor dan kontrak kerja juga bisa melarang perekaman. Cara paling aman tetap sama: rekam hanya rapat yang kamu ikuti, dan pastikan semua peserta tahu serta setuju. Kalau ragu, tanyakan ke bagian hukum atau HR di tempatmu.
