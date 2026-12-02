# Casing KIN S1

Satu file parametrik OpenSCAD, empat bagian cetak.

| File | Bagian | Cetak |
|---|---|---|
| [`stl/kin_s1_coupon.stl`](stl/kin_s1_coupon.stl) | kupon uji | **cetak ini dulu**, ±15 menit |
| [`stl/kin_s1_front.stl`](stl/kin_s1_front.stl) | muka depan | muka menghadap bed, tanpa support |
| [`stl/kin_s1_lid.stl`](stl/kin_s1_lid.stl) | tutup belakang | sisi luar menghadap bed |
| [`stl/kin_s1_buttons.stl`](stl/kin_s1_buttons.stl) | 3 tutup tombol | flens menghadap bed |

PETG atau PLA+, layer 0,2 mm, 3 dinding, infill 25%, ±25 g total. Tiga sekrup M2×6 tapping.

![Render casing](../../docs/gambar/casing-urai.png)

## Mengubah ukuran

Buka `kin_case.scad` di OpenSCAD dan pakai panel **Customizer**, atau ubah angka di bagian atas file. Parameter yang paling sering perlu disesuaikan dengan modulmu: ukuran papan e-paper, posisi USB-C (`usb_y`, `usb_z`), dan diameter lubang sekrup. Semua parameter dijelaskan di [docs/06-casing.md](../../docs/06-casing.md).

Untuk melihat rakitan, set `part` ke `assembly` atau `exploded`.

## Merender ulang

```bash
scripts/render-stl.sh            # dari akar repo
```

Koordinat: Y ke atas, Z dari muka depan (z = 0) ke belakang. Dilihat dari belakang, X ke kanan. Dilihat dari depan, lubang tali ada di kiri atas, sedangkan USB-C dan sakelar di sisi kanan.
