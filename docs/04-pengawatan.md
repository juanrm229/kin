# 04 · Pengawatan

Semua modul disambung dengan kabel silikon 30 AWG, tanpa PCB khusus. Satu potong PCB lubang kecil dipakai untuk regulator dan satu lagi untuk tombol. Peta pin yang sama ada di [`firmware/include/config.h`](../firmware/include/config.h) dan [`hardware/wiring/pinout.csv`](../hardware/wiring/pinout.csv). Gambar ringkasnya ada di [`hardware/wiring/wiring.svg`](../hardware/wiring/wiring.svg).

![Diagram pengawatan KIN S1](../hardware/wiring/wiring.svg)

## Jalur daya

```
USB-C di ESP32-C3 ──► pin 5V ──►|── SS14 ──► TP4056 IN+         (hanya saat dicolok)
                                             TP4056 B+/B− ◄──► LiPo 500 mAh (dengan PCM)
TP4056 OUT+ ──► sakelar geser ──► VBAT_SW ──► MCP1700 VIN
                                              MCP1700 VOUT ──► 3V3 (pin 3V3 ESP32 + semua modul)
semua GND, IN−, OUT− ──────────────────────► GND
```

- **Baterai selalu menyuplai sistem lewat MCP1700.** USB hanya mengisi baterai, jadi satu port USB-C di ESP32 dipakai untuk isi daya sekaligus data.
- **Dioda SS14** (garis putih di badan dioda menghadap ke TP4056) mencegah arus balik dari rail 3V3 ke TP4056 saat KIN tidur tanpa USB.
- **Sakelar geser** memutus beban, tapi pengisian tetap berjalan saat sakelar OFF.
- LDO bawaan SuperMini tetap terhubung ke pin 5V. Saat USB dicolok, ia ikut menyuplai 3V3 sehingga ESP32 bisa di-flash walau sakelar OFF.

### Papan regulator (PCB lubang ±14 × 9 mm)

MCP1700 TO-92, dilihat dari sisi datar dengan kaki menghadap ke bawah: **1 = GND, 2 = VIN, 3 = VOUT**.

| Komponen | Dari | Ke |
|---|---|---|
| MCP1700 VIN | VBAT_SW (dari sakelar) | |
| 1 µF keramik | VIN | GND |
| 1 µF keramik | VOUT | GND |
| 220 µF 6,3 V | VOUT (+) | GND (−) |
| 1 MΩ | VBAT_SW | titik BAT_ADC |
| 1 MΩ | titik BAT_ADC | GND |
| 100 nF | titik BAT_ADC | GND |

Kapasitor 220 µF menahan lonjakan arus saat e-paper refresh dan saat radio ESP-NOW menyala. Tanpanya ESP32 bisa reset di baterai yang mulai lemah.

## Peta pin ESP32-C3 SuperMini

Urutan pin pada kedua baris header, dengan USB-C di atas. Papan dari penjual yang berbeda bisa menaruh baris ini di sisi yang berlawanan, jadi **pegangan utamanya selalu tulisan di silkscreen papanmu**:

```
            ┌──[USB-C]──┐
      5V  ──┤           ├── GPIO5   ACC_INT
     GND  ──┤           ├── GPIO6   EPD_SCK
     3V3  ──┤  ESP32-C3 ├── GPIO7   EPD_MOSI
BTN_C  4  ──┤  SuperMini├── GPIO8   I2C_SDA
BTN_B  3  ──┤           ├── GPIO9   I2C_SCL
BTN_A  2  ──┤           ├── GPIO10  EPD_CS
EPD_RST 1 ──┤           ├── GPIO20  EPD_BUSY
BAT_ADC 0 ──┤           ├── GPIO21  EPD_DC
            └───────────┘
```

Di dalam casing, ESP32-C3 dipasang dengan USB-C menghadap dinding samping. Tandai setiap kabel dengan nomor GPIO sebelum menyolder.

| GPIO | Fungsi | Tujuan | Catatan |
|---:|---|---|---|
| 0 | BAT_ADC | titik tengah pembagi 1M/1M | ADC1, dibaca tiap bangun |
| 1 | EPD_RST | e-paper RST | |
| 2 | BTN_A | tombol A ke GND | pull-up 100k ke 3V3. Pin strapping, jadi **jangan tekan A saat menyalakan** |
| 3 | BTN_B | tombol B ke GND | pull-up 100k ke 3V3 |
| 4 | BTN_C | tombol C ke GND | pull-up 100k ke 3V3 |
| 5 | ACC_INT | ADXL345 INT1 | aktif rendah |
| 6 | EPD_SCK | e-paper CLK (kadang ditulis SCL) | |
| 7 | EPD_MOSI | e-paper DIN (kadang ditulis SDA) | |
| 8 | I2C_SDA | ADXL345 SDA, PCF8563 SDA | LED biru papan ada di pin ini |
| 9 | I2C_SCL | ADXL345 SCL, PCF8563 SCL | tombol BOOT papan ada di pin ini |
| 10 | EPD_CS | e-paper CS | |
| 20 | EPD_BUSY | e-paper BUSY | U0RXD, menjadi masukan saat boot |
| 21 | EPD_DC | e-paper D/C | U0TXD. ROM mencetak log boot di sini, dan itu aman karena DC adalah masukan layar |

**Kenapa BUSY di GPIO20, bukan 21:** saat boot, ROM ESP32-C3 mengirim log ke GPIO21. Kalau BUSY (keluaran dari layar) disambung ke situ, dua keluaran saling melawan. DC adalah masukan di sisi layar dan diabaikan selama CS tidak aktif, jadi DC aman di GPIO21.

**Kenapa tombol di GPIO2–4 dan sensor di GPIO5:** di ESP32-C3 hanya GPIO0–5 yang bisa membangunkan chip dari deep sleep.

## Sambungan per modul

### E-paper WeAct 1,54 in (8 pin)

| Pin layar | Ke |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA / DIN | GPIO7 |
| SCL / CLK | GPIO6 |
| CS | GPIO10 |
| DC | GPIO21 |
| RES / RST | GPIO1 |
| BUSY | GPIO20 |

Solder kabel langsung ke lubang header di belakang papan, lalu potong sisa kaki supaya papan rata.

### GY-291 ADXL345

| Pin modul | Ke |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO8 |
| SCL | GPIO9 |
| INT1 | GPIO5 |
| SDO | GND (alamat 0x53) |
| CS | 3V3 (mode I2C; sebagian modul sudah menariknya ke atas) |

### PCF8563

| Pin modul | Ke |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO8 |
| SCL | GPIO9 |
| INT, CLKOUT | tidak disambung |

Kalau modulnya punya dudukan baterai koin, boleh dilepas karena RTC disuplai terus dari LiPo selama sakelar ON.

### TP4056 Type-C dengan proteksi

| Pin | Ke |
|---|---|
| IN+ | katoda dioda SS14 (anoda ke pin 5V ESP32) |
| IN− | GND |
| B+ / B− | kabel merah / hitam baterai |
| OUT+ | kaki tengah sakelar geser |
| OUT− | GND |

Port USB-C milik TP4056 tidak dipakai, dan modulnya tertutup di dalam casing.

### Papan tombol (PCB lubang ±40 × 9 mm)

Tiga tactile 6×6 berjarak **12,7 mm** (5 lubang). Satu kaki tiap tombol ke GND bersama. Kaki lainnya ke GPIO2 (A, kiri dilihat dari depan), GPIO3 (B, tengah), dan GPIO4 (C, kanan), masing-masing dengan resistor 100 kΩ ke 3V3.

Tiang di casing punya pin kecil Ø0,9 mm yang masuk ke lubang PCB, jadi papan tombol terkunci posisinya. Lihat [06-casing.md](06-casing.md).

## Modifikasi sebelum menyolder

1. **TP4056: ganti R_PROG ke 4,7 kΩ.** Resistor bawaan 1,2 kΩ mengisi 1 A, terlalu besar untuk baterai 500 mAh. Dengan 4,7 kΩ arusnya ±255 mA (0,5 C). R_PROG biasanya bertanda `122` dan terletak dekat pin 2 chip TP4056.
2. **Lepas LED** di TP4056 (merah dan biru), di PCF8563 (kalau ada), di GY-291 (kalau ada), dan LED daya merah di SuperMini. Satu LED daya bisa memboroskan ±1 mA, sedangkan seluruh KIN saat tidur hanya ±55 µA. Indikator pengisian akan tampil di layar.
3. **Opsional, untuk arus tidur paling kecil:** LED biru di GPIO8 boleh dilepas. Untuk penghematan paling besar, LDO bawaan SuperMini (SOT-23-5 dekat USB) juga bisa dilepas. Setelah itu KIN hanya hidup dari baterai, jadi sakelar harus ON saat flash.

## Cek sebelum menyambung baterai

Dengan multimeter, mode tahanan, pastikan:

- 3V3 ke GND **tidak** 0 Ω (tidak ada hubungan singkat)
- VBAT_SW ke GND tidak 0 Ω
- B+ ke B− di TP4056 tidak 0 Ω

Lalu colok USB **tanpa baterai**, sakelar OFF:

- Pin 5V ke GND: ±5 V
- TP4056 IN+ ke GND: ±4,7 V (setelah dioda)
- Pin 3V3 ke GND: 3,3 V (dari LDO bawaan)

Baru setelah itu sambungkan baterai. Lihat juga [11-keselamatan.md](11-keselamatan.md).
