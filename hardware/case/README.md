# Casing KIN

Empat file parametrik OpenSCAD: `kin_case.scad` untuk S1, `kin_saku.scad` untuk edisi Saku tanpa solder, `kin_kartu.scad` untuk edisi Kartu setipis dompet, dan `kin_waveshare.scad` untuk papan jadi Waveshare ESP32-S3-ePaper-1.54 seukuran kartu ATM.

## KIN S1

| File | Bagian | Cetak |
|---|---|---|
| [`stl/kin_s1_coupon.stl`](stl/kin_s1_coupon.stl) | kupon uji | **cetak ini dulu**, ±15 menit |
| [`stl/kin_s1_front.stl`](stl/kin_s1_front.stl) | muka depan | muka menghadap bed, tanpa support |
| [`stl/kin_s1_lid.stl`](stl/kin_s1_lid.stl) | tutup belakang | sisi luar menghadap bed |
| [`stl/kin_s1_buttons.stl`](stl/kin_s1_buttons.stl) | 3 tutup tombol | flens menghadap bed |

PETG atau PLA+, layer 0,2 mm, 3 dinding, infill 25%, ±25 g total. Tiga sekrup M2×6 tapping.

![Render casing](../../docs/gambar/casing-urai.png)

## KIN Saku

| File | Bagian | Cetak |
|---|---|---|
| [`stl/kin_saku_coupon.stl`](stl/kin_saku_coupon.stl) | kupon uji: soket tombol, boss, lubang USB-C | **cetak ini dulu** |
| [`stl/kin_saku_front.stl`](stl/kin_saku_front.stl) | badan dengan muka depan | muka menghadap bed, tanpa support |
| [`stl/kin_saku_lid.stl`](stl/kin_saku_lid.stl) | tutup belakang | sisi luar menghadap bed |
| [`stl/kin_saku_buttons.stl`](stl/kin_saku_buttons.stl) | 3 tutup tombol | flens menghadap bed |

PETG atau PLA+, layer 0,2 mm, 3 dinding, infill 20%, ±60 g total. Empat sekrup M2×6. **Ukur posisi USB-C dulu** (`usb_y`, `usb_z`) sebelum mencetak badan. Caranya ada di [docs/12-edisi-saku.md](../../docs/12-edisi-saku.md#2-ukur-posisi-usb-c-sebelum-mencetak-casing).

![Render KIN Saku](../../docs/gambar/saku-urai.png)

## KIN Kartu

| File | Bagian | Cetak |
|---|---|---|
| [`stl/kin_kartu_coupon.stl`](stl/kin_kartu_coupon.stl) | kupon uji: soket tombol, boss, lubang USB-C | **cetak ini dulu** |
| [`stl/kin_kartu_front.stl`](stl/kin_kartu_front.stl) | baki dengan muka depan | muka menghadap bed, tanpa support |
| [`stl/kin_kartu_cover.stl`](stl/kin_kartu_cover.stl) | tutup baki 0,8 mm | rata di bed |
| [`stl/kin_kartu_sleeve.stl`](stl/kin_kartu_sleeve.stl) | slot kartu dengan pasak | sisi belakang menghadap bed |
| [`stl/kin_kartu_buttons.stl`](stl/kin_kartu_buttons.stl) | 3 tutup tombol | flens menghadap bed |

PETG, layer 0,12–0,16 mm (dindingnya tipis), 3 dinding, infill 30%, ±20 g total. Dua sekrup M2×8. Ukur `usb_z` dulu, caranya ada di [docs/13-edisi-kartu.md](../../docs/13-edisi-kartu.md#2-ukur-posisi-usb-c).

![Render KIN Kartu](../../docs/gambar/kartu-urai.png)

## KIN Kartu Waveshare

| File | Bagian | Cetak |
|---|---|---|
| [`stl/kin_waveshare_coupon.stl`](stl/kin_waveshare_coupon.stl) | kupon uji: lubang tombol, celah microSD, boss | **cetak ini dulu** |
| [`stl/kin_waveshare_front.stl`](stl/kin_waveshare_front.stl) | badan dengan muka depan | muka menghadap bed, tanpa support |
| [`stl/kin_waveshare_cover.stl`](stl/kin_waveshare_cover.stl) | tutup belakang dengan empat tabung | sisi rata menghadap bed |
| [`stl/kin_waveshare_buttons.stl`](stl/kin_waveshare_buttons.stl) | 3 tutup tombol (1 cadangan) | flens menghadap bed |

PETG, layer 0,12–0,16 mm, 3 dinding, infill 30%, ≤17 g. Empat sekrup M2×10 tapping. Ukuran papan diambil dari model STEP resmi Waveshare. Panduan: [docs/16-edisi-waveshare.md](../../docs/16-edisi-waveshare.md). Render ulang: `python scripts/render-waveshare.py`.

![Render KIN Kartu Waveshare](../../docs/gambar/waveshare-urai.png)

## Mengubah ukuran

Buka `kin_case.scad` di OpenSCAD dan pakai panel **Customizer**, atau ubah angka di bagian atas file. Parameter yang paling sering perlu disesuaikan dengan modulmu: ukuran papan e-paper, posisi USB-C (`usb_y`, `usb_z`), dan diameter lubang sekrup. Semua parameter dijelaskan di [docs/06-casing.md](../../docs/06-casing.md).

Untuk melihat rakitan, set `part` ke `assembly` atau `exploded`.

## Merender ulang

```bash
scripts/render-stl.sh            # dari akar repo
```

Koordinat: Y ke atas, Z dari muka depan (z = 0) ke belakang. Dilihat dari belakang, X ke kanan. Dilihat dari depan, lubang tali ada di kiri atas, sedangkan USB-C dan sakelar di sisi kanan.
