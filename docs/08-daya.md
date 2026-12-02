# 08 · Anggaran daya

> **Status: perkiraan dari datasheet, belum diukur di unit fisik.** Kalau kamu sudah merakit dan mengukur, kirim hasilnya lewat issue "Laporan rakit". Angka di sini akan diganti dengan hasil ukur.

Baterai: LiPo 500 mAh. Terpakai ±85% (dari 4,2 V sampai batas 3,30 V), jadi **±425 mAh**.

## Saat tidur

| Bagian | Arus | Sumber angka |
|---|---:|---|
| ESP32-C3 deep sleep (timer + GPIO wake) | 5 µA | datasheet ESP32-C3 |
| ADXL345, mode activity 12,5 Hz low power | 34 µA | datasheet ADXL345, tabel IDD |
| LDO di GY-291 dan WeAct (tipe XC6206) | 2 µA | datasheet XC6206, Iq ±1 µA tiap LDO |
| E-paper hibernasi | 1 µA | datasheet SSD1681 |
| PCF8563 | 0,3 µA | datasheet PCF8563 |
| MCP1700 | 1,6 µA | datasheet MCP1700 |
| Pembagi baterai 1M + 1M | 2 µA | 4 V / 2 MΩ |
| PCM baterai + TP4056 tanpa masukan | 5 µA | datasheet DW01 dan TP4056 |
| LDO bawaan SuperMini (arus balik) | 0–40 µA | **belum diketahui**; hilang kalau LDO dilepas |
| **Total tidur** | **±51 µA** | tanpa LDO bawaan |

## Saat bangun

| Kegiatan | Asumsi | Rata-rata |
|---|---|---:|
| Tick 15 menit (partial refresh) | 1,2 dtk × 25 mA setiap 900 dtk | 33 µA |
| Refresh penuh sejam sekali | tambahan 2,5 dtk × 25 mA setiap 3600 dtk | 17 µA |
| Interaksi tombol | 5 sesi/hari × 50 dtk × 22 mA | 64 µA |
| Bangun karena gerakan | 40×/hari × 0,2 dtk × 20 mA | 2 µA |
| Soul Link | 1×/minggu × 20 dtk × 80 mA | 3 µA |
| **Total bangun** | | **±119 µA** |

## Hasil

**Rata-rata ±170 µA**, jadi 425 mAh / 0,17 mA ≈ 2.500 jam ≈ **3,5 bulan**.

Dengan pemakaian lebih sering (15 sesi/hari) dan LDO bawaan yang tidak dilepas, rata-rata naik ke ±400 µA, kira-kira 6 minggu. Karena itu klaim yang dipakai di halaman produk adalah **±2–3 bulan per isi daya**.

## Yang paling berpengaruh

1. **Interaksi.** Setiap detik layar menyala dengan CPU aktif menghabiskan ±500 kali lipat arus tidur. Batas 45 detik tanpa tombol bisa diturunkan di `config.h` (`IDLE_SLEEP_MS`).
2. **ADXL345.** Hampir 70% arus tidur. Mode activity di 6,25 Hz menghemat ±10 µA, tapi deteksi gerak jadi sedikit lebih lambat.
3. **LED.** Satu LED daya yang lupa dilepas menambah ±1.000 µA, enam kali lipat seluruh anggaran.
4. **LDO bawaan SuperMini.** Lihat [04-pengawatan.md](04-pengawatan.md#modifikasi-sebelum-menyolder).

## Cara mengukur

1. Pasang multimeter mode µA **seri** di antara TP4056 OUT+ dan sakelar.
2. Nyalakan, tunggu KIN tidur (45 detik tanpa tombol).
3. Baca arus saat tidur. Targetnya < 80 µA. Kalau > 500 µA, ada LED atau modul yang belum masuk mode hemat.
4. Untuk rata-rata keseluruhan, pakai alat ukur USB yang mencatat mAh, atau catat persen baterai setiap hari selama seminggu lewat `INFO`.

Catatan: saat KIN bangun, arus melonjak ke puluhan mA. Multimeter di rentang µA bisa membuat tegangan turun dan ESP32 reset. Ukur arus tidur dulu, lalu pindahkan ke rentang mA sebelum menekan tombol.

## Pengisian

R_PROG 4,7 kΩ memberi ±255 mA (0,5 C), jadi isi penuh dari kosong ±2,5 jam. Pengisian berjalan walau sakelar OFF.
