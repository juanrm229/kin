# Ikut membangun KIN

Terima kasih sudah mampir. KIN adalah proyek kecil yang terbuka, dan bantuan paling berharga saat ini adalah **orang yang merakit unit sungguhan lalu melaporkan hasilnya**.

## Cara membantu

| Bantuan | Caranya |
|---|---|
| Merakit dan melapor | Buka issue **Laporan rakit**. Sertakan foto, arus tidur, dan bagian yang sulit. |
| Menemukan bug | Buka issue **Laporan bug**. Sertakan output `INFO` dan, kalau bisa, `DUMP`. |
| Usul fitur | Buka issue **Ide fitur**. Ceritakan pengalaman yang ingin dirasakan, bukan hanya fiturnya. |
| Memperbaiki dokumen | Langsung kirim pull request. Salah ketik dan kalimat membingungkan juga penting. |
| Varian casing | Ubah parameter di `kin_case.scad`, kirim PR dengan foto hasil cetak. |

## Menyiapkan lingkungan

```bash
# tes dunia (Node 18+)
node --test tests/world.test.mjs

# firmware (PlatformIO)
cd firmware
pio run -e kin-s1
pio test -e native      # butuh gcc

# simulator
npx serve .             # buka http://localhost:3000/web/

# casing (OpenSCAD 2021.01+)
scripts/render-stl.sh
```

## Aturan penting

1. **Aturan dunia ada di dua tempat.** `web/world.js` adalah acuan, dan `firmware/src/world.cpp` harus sama persis. Kalau kamu mengubah salah satu, ubah juga yang lain, perbarui `tests/vectors.json` dan `SELFTEST_DIGEST`, dan jelaskan di PR kenapa digest berubah. Lihat [docs/05-firmware.md](docs/05-firmware.md#mengubah-aturan-dunia).
2. **Tampilan juga ada di dua tempat.** `web/sim.js` adalah port dari `ui.cpp` dan `art.cpp`. Perubahan tampilan harus diterapkan di keduanya.
3. **Teks hanya ASCII.** Font perangkat 5×7 tidak punya huruf beraksen atau emoji.
4. **Tidak ada hukuman.** Fitur yang membuat KIN sakit, mati, atau memarahi pemilik karena ditinggal tidak akan diterima. Baca [docs/01-konsep.md](docs/01-konsep.md).
5. **Hemat daya adalah fitur.** Perubahan firmware yang membuat KIN lebih lama bangun harus menyebut perkiraan dampaknya pada baterai.
6. **Pin di satu tempat.** Peta pin hanya diubah di `firmware/include/config.h`, lalu `hardware/wiring/pinout.csv` dan `docs/04-pengawatan.md` disesuaikan.

## Gaya

- Dokumen dan teks di perangkat: Bahasa Indonesia yang hangat dan sederhana.
- Kode dan komentar kode: bahasa Inggris.
- C++: gnu++17, tanpa alokasi dinamis di jalur bangun-tidur.
- JS: ES module, tanpa dependensi.
- Format mengikuti `.editorconfig`.

## Pull request

- Satu PR untuk satu perubahan.
- Semua workflow CI harus hijau.
- Untuk perubahan perangkat keras, sertakan foto atau hasil ukur.
- Dengan mengirim PR, kamu setuju kontribusimu dilisensikan sama dengan bagian repo yang diubah (MIT untuk kode, CC BY 4.0 untuk desain dan dokumen).

Semua interaksi di proyek ini mengikuti [Kode Etik](CODE_OF_CONDUCT.md).
