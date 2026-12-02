# Firmware KIN S1

ESP32-C3 SuperMini · Arduino · PlatformIO

```bash
pio run -e kin-s1 -t upload     # kompilasi dan unggah
pio device monitor              # serial 115200, ketik HELP
pio test -e native              # tes kesamaan dunia C++ dengan JS (butuh gcc)
```

- Peta pin dan setelan: [`include/config.h`](include/config.h)
- Penjelasan lengkap: [docs/05-firmware.md](../docs/05-firmware.md)
- Aturan dunia: [docs/07-dunia-kin.md](../docs/07-dunia-kin.md)

Setelah mengunggah, ketik `SELFTEST`. Hasilnya harus `SELFTEST 1880201507 OK`.

| Modul | Tugas |
|---|---|
| `main.cpp` | bangun → kerja → tidur |
| `world.cpp` | mesin dunia, salinan `web/world.js` |
| `ui.cpp`, `art.cpp` | layar dan gambar kamar |
| `hal.cpp` | PCF8563, ADXL345, baterai, tombol |
| `storage.cpp` | LittleFS: snapshot + log kejadian |
| `soullink.cpp` | ESP-NOW antar-KIN |
| `serialcmd.cpp` | perintah untuk Meja KIN |
