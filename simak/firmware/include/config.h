// SIMAK: pin dan nilai bawaan. Peta pin lengkap ada di docs/03-perakitan.md.
#pragma once

// Mikrofon INMP441 x2 (L/R mik A ke GND = kiri, mik B ke 3V3 = kanan)
#define PIN_I2S_SCK   4
#define PIN_I2S_WS    5
#define PIN_I2S_SD    6

// microSD (SPI)
#define PIN_SD_CS     10
#define PIN_SD_MOSI   11
#define PIN_SD_SCK    12
#define PIN_SD_MISO   13

// Tombol ke GND (pull-up internal). Harus RTC GPIO supaya bisa membangunkan dari deep sleep.
#define PIN_TOMBOL    2
// LED merah "sedang merekam" lewat 1 kΩ ke GND. Selalu menyala saat merekam: tanda untuk semua orang di ruangan.
#define PIN_LED       7
// Baterai lewat pembagi 100k/100k
#define PIN_BAT       1
// RTC PCF8563 opsional
#define PIN_SDA       8
#define PIN_SCL       9

// Audio
#define FS_HZ         16000
#define FRAME_N       320            // 20 ms, sama dengan vad.h
#define PREROLL_MS    1000           // suara sebelum pemicu yang ikut terekam
#define START_FRAMES  15             // bicara 300 ms berturut-turut baru mulai merekam (pintu dibanting tidak)
#define MSGBUF_BYTES  (64 * 1024)    // antrean ke task penulis SD: ±0,5 s audio stereo
#define FLUSH_MS      5000           // header WAV dan data disimpan tiap 5 s: listrik putus = hilang <=5 s
#define MAX_FILE_S    (4 * 3600)     // rekaman lebih panjang dipotong menjadi berkas baru

// Baterai
#define BAT_KOSONG_MV 3400
#define BAT_PENUH_MV  4150

// Bawaan /simak.txt
#define DEF_DIAM_BERHENTI_S 120
#define DEF_TIDUR_MENIT     120
#define DEF_PENGUATAN_DB    24
#define DEF_JARAK_MM        59
