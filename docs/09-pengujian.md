# 09 · Pengujian

Ada tiga lapis pengujian: otomatis di komputer, di perangkat lewat serial, dan pemakaian nyata. Salin daftar ini ke issue "Laporan rakit" lalu centang yang sudah dicoba.

## A. Otomatis (tanpa perangkat)

| Tes | Perintah | Dijalankan CI |
|---|---|---|
| Aturan dunia (11 tes) | `node --test tests/world.test.mjs` | `world-tests.yml` |
| C++ sama dengan JS | `cd firmware && pio test -e native` | `firmware.yml` |
| Firmware terkompilasi | `cd firmware && pio run -e kin-s1` | `firmware.yml` |
| Casing terender | `scripts/render-stl.sh` | `cad.yml` |

## B. Di meja (sebelum masuk casing)

### Listrik
- [ ] Tidak ada hubungan singkat 3V3, VBAT_SW, B+ ke GND
- [ ] USB tanpa baterai: 5V ±5 V, TP4056 IN+ ±4,7 V, 3V3 3,3 V
- [ ] Dengan baterai, sakelar ON, USB dicabut: 3V3 antara 3,25 dan 3,35 V
- [ ] Arus tidur < 80 µA (lihat [08-daya.md](08-daya.md#cara-mengukur))

### Firmware
- [ ] `SELFTEST` menghasilkan `SELFTEST 1880201507 OK`
- [ ] `INFO` menunjukkan `"rtc":true` dan `"acc":true`
- [ ] Tegangan di `INFO` berbeda < 50 mV dari multimeter di B+
- [ ] `TIME` lewat Meja KIN, lalu jam di layar sama dengan komputer

### Layar dan tombol
- [ ] Beranda tampil lengkap: nama, jam, baterai, kamar, meter, tiga label tombol
- [ ] A turun, B pilih, C kembali di semua menu
- [ ] Teks panjang bisa digulir
- [ ] Tidak ada bayangan setelah 8 kali partial refresh (refresh penuh membersihkannya)

### Tidur dan bangun
- [ ] 45 detik tanpa tombol, KIN tidur, gambar tetap
- [ ] Tombol apa saja membangunkan dan langsung diproses
- [ ] Setelah 15 menit, jam di layar maju tanpa disentuh
- [ ] Goyang 3 menit lalu diam 1 menit, maka muncul catatan gerak di `EXPORT` (setelah 30 menit akumulasi)

## C. Setelah masuk casing

- [ ] Ketiga tombol terasa "klik" dan kembali sendiri
- [ ] Gambar di jendela sejajar, tidak ada tepi putih atau terpotong
- [ ] USB-C bisa dicolok penuh, isi daya dan data jalan
- [ ] Sakelar bisa digeser dengan kuku
- [ ] Tidak ada bunyi kocak saat digoyang
- [ ] Tali ditarik kuat-kuat, casing tidak retak

## D. Pemakaian nyata (minggu pertama)

- [ ] Hari 1: ritual pertama memberi benda museum
- [ ] Hari 2: ada mimpi tentang benda kemarin
- [ ] Hari 3: surat pertama datang, dibalas
- [ ] Tinggalkan 2 hari: catatan Kepulangan muncul
- [ ] Soul Link dengan KIN lain (kalau ada)
- [ ] Catat persen baterai setiap hari. Penurunan < 2% per hari berarti sesuai perkiraan

## Simulator sebagai pembanding

Halaman utama (`web/index.html`) menjalankan logika dan gambar yang sama. Kalau perilaku perangkat berbeda dari simulator dengan tindakan yang sama, itu bug. Laporkan dengan output `DUMP` supaya bisa diputar ulang.
