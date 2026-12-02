## Apa yang berubah

<!-- Satu atau dua kalimat. -->

## Kenapa

<!-- Masalah atau issue yang diselesaikan. -->

## Cek

- [ ] `node --test tests/world.test.mjs` lulus
- [ ] `pio run -e kin-s1` terkompilasi tanpa peringatan baru
- [ ] Kalau aturan dunia berubah: `world.js` dan `world.cpp` sama, `tests/vectors.json` dan `SELFTEST_DIGEST` diperbarui, alasan perubahan digest dijelaskan di atas
- [ ] Kalau tampilan berubah: `sim.js` ikut diubah, dan tangkapan layar simulator disertakan
- [ ] Kalau pin berubah: `config.h`, `pinout.csv`, dan `docs/04-pengawatan.md` sama
- [ ] Kalau casing berubah: STL dirender ulang dengan `scripts/render-stl.sh`
- [ ] Dampak pada baterai sudah dipikirkan
- [ ] Dokumen yang terkait sudah diperbarui
