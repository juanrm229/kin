// SIMAK: perekam rapat yang mendengar sendiri.
//
// Alur:
//   DENGAR  : I2S terus berjalan, 1 s terakhir disimpan di cincin. VAD memeriksa tiap 20 ms.
//   REKAM   : bicara 300 ms -> berkas baru, isi cincin ditulis dulu (kata pertama tidak terpotong).
//             Berhenti setelah DIAM_BERHENTI detik tanpa bicara.
//   SAMBUNG : dicolok ke komputer -> rekaman ditutup, kartu SD tampil sebagai flashdisk.
//             Dicabut -> mulai ulang.
//   TIDUR   : tahan tombol 4 s, baterai habis, atau lama tanpa suara. Bangun dengan tombol.
//
// Pembagian kerja: loop() (core 1) membaca I2S dan tidak pernah menyentuh kartu SD.
// Semua penulisan lewat satu antrean pesan ke task penulis (core 0), jadi jeda tulis kartu
// (bisa 100-250 ms) tidak membuat audio tersendat.

#include <Arduino.h>
#include <FS.h>
#include <SD.h>
#include <SPI.h>
#include <USB.h>
#include <USBMSC.h>
#include <Wire.h>
#include <driver/i2s.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <freertos/message_buffer.h>
#include <sys/time.h>

#include "config.h"
#include "tombol.h"
#include "vad.h"

// ---------------------------------------------------------------- pengaturan (/simak.txt)

struct Pengaturan {
  bool otomatis = true;
  vad::Kepekaan kepekaan = vad::SEDANG;
  int penguatan_db = DEF_PENGUATAN_DB;
  int diam_berhenti_s = DEF_DIAM_BERHENTI_S;
  int tidur_menit = DEF_TIDUR_MENIT;
  int jarak_mm = DEF_JARAK_MM;
  bool tukar = false;
  int led = 30;  // kecerahan LED rekam, persen
} cfg;

static const char *CFG_BAWAAN =
    "# SIMAK pengaturan. Ubah, simpan, cabut USB. Baris diawali # diabaikan.\n"
    "\n"
    "# otomatis = mulai merekam saat ada orang bicara. manual = hanya saat tombol diketuk.\n"
    "mode=otomatis\n"
    "# rendah | sedang | tinggi. Tinggi menangkap suara pelan, tapi juga lebih sering terpicu bising.\n"
    "kepekaan=sedang\n"
    "# penguatan mikrofon dalam dB: 0, 6, 12, 18, 24, 30\n"
    "penguatan=24\n"
    "# berhenti merekam setelah sekian detik tanpa bicara\n"
    "diam_berhenti=120\n"
    "# tidur setelah sekian menit tanpa suara (0 = tidak pernah). Saat tidur SIMAK tidak mendengar.\n"
    "tidur_setelah=120\n"
    "# jarak antar lubang mikrofon dalam mm. Ukur di casingmu, pendamping memakainya untuk arah suara.\n"
    "jarak_mm=59\n"
    "# 1 bila kiri dan kanan tertukar (pendamping: tepuk di dekat mik kiri lalu lihat laporan)\n"
    "tukar_kanal=0\n"
    "# kecerahan LED rekam 5-100 persen. LED tidak bisa dimatikan saat merekam.\n"
    "led=30\n";

static void baca_pengaturan() {
  if (!SD.exists("/simak.txt")) {
    File f = SD.open("/simak.txt", FILE_WRITE);
    if (f) {
      f.print(CFG_BAWAAN);
      f.close();
    }
  }
  File f = SD.open("/simak.txt");
  if (!f) return;
  while (f.available()) {
    String line = f.readStringUntil('\n');
    line.trim();
    if (line.isEmpty() || line[0] == '#') continue;
    int eq = line.indexOf('=');
    if (eq < 0) continue;
    String k = line.substring(0, eq), v = line.substring(eq + 1);
    k.trim();
    v.trim();
    v.toLowerCase();
    if (k == "mode") cfg.otomatis = v != "manual";
    else if (k == "kepekaan") cfg.kepekaan = v == "rendah" ? vad::RENDAH : v == "tinggi" ? vad::TINGGI : vad::SEDANG;
    else if (k == "penguatan") cfg.penguatan_db = constrain(v.toInt() / 6 * 6, 0, 30);
    else if (k == "diam_berhenti") cfg.diam_berhenti_s = constrain(v.toInt(), 10, 3600);
    else if (k == "tidur_setelah") cfg.tidur_menit = constrain(v.toInt(), 0, 24 * 60);
    else if (k == "jarak_mm") cfg.jarak_mm = constrain(v.toInt(), 10, 200);
    else if (k == "tukar_kanal") cfg.tukar = v.toInt() != 0;
    else if (k == "led") cfg.led = constrain(v.toInt(), 5, 100);
  }
  f.close();
}

// ---------------------------------------------------------------- jam

RTC_DATA_ATTR static bool jam_pasti = false;   // bertahan selama deep sleep
RTC_DATA_ATTR static uint32_t nomor_berikut = 0;
static bool ada_rtc = false;

static uint8_t bcd2(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }
static uint8_t dec2(uint8_t v) { return ((v / 10) << 4) | (v % 10); }

static bool rtc_baca(time_t &out) {
  Wire.beginTransmission(0x51);
  Wire.write(0x02);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom(0x51, 7) != 7) return false;
  uint8_t r[7];
  for (int i = 0; i < 7; i++) r[i] = Wire.read();
  if (r[0] & 0x80) return false;  // VL: baterai RTC pernah habis, jam tidak sah
  struct tm t = {};
  t.tm_sec = bcd2(r[0] & 0x7F);
  t.tm_min = bcd2(r[1] & 0x7F);
  t.tm_hour = bcd2(r[2] & 0x3F);
  t.tm_mday = bcd2(r[3] & 0x3F);
  t.tm_mon = bcd2(r[5] & 0x1F) - 1;
  t.tm_year = bcd2(r[6]) + 100;
  out = mktime(&t);  // TZ = UTC
  return out > 1700000000;
}

static void rtc_tulis(time_t now) {
  struct tm t;
  gmtime_r(&now, &t);
  Wire.beginTransmission(0x51);
  Wire.write(0x02);
  Wire.write(dec2(t.tm_sec));
  Wire.write(dec2(t.tm_min));
  Wire.write(dec2(t.tm_hour));
  Wire.write(dec2(t.tm_mday));
  Wire.write(t.tm_wday);
  Wire.write(dec2(t.tm_mon + 1));
  Wire.write(dec2(t.tm_year - 100));
  Wire.endTransmission();
}

static void setel_jam(time_t epoch) {
  struct timeval tv = {epoch, 0};
  settimeofday(&tv, nullptr);
  jam_pasti = true;
  if (ada_rtc) rtc_tulis(epoch);
}

static void siapkan_jam() {
  setenv("TZ", "UTC0", 1);
  tzset();
  Wire.begin(PIN_SDA, PIN_SCL, 100000);
  Wire.beginTransmission(0x51);
  ada_rtc = Wire.endTransmission() == 0;
  // jam.txt ditulis pendamping saat impor: paling baru, menang
  if (SD.exists("/jam.txt")) {
    File f = SD.open("/jam.txt");
    long ep = f ? f.parseInt() : 0;
    if (f) f.close();
    SD.remove("/jam.txt");
    if (ep > 1700000000) {
      setel_jam(ep + 5);  // ±5 s antara impor dan perangkat menyala ulang
      return;
    }
  }
  time_t t;
  if (ada_rtc && rtc_baca(t)) {
    struct timeval tv = {t, 0};
    settimeofday(&tv, nullptr);
    jam_pasti = true;
  }
  // tanpa RTC: jam_pasti dari sesi sebelumnya tetap (jam sistem berjalan selama deep sleep)
}

// ---------------------------------------------------------------- antrean ke penulis SD

enum Jenis : uint8_t { M_BUKA = 1, M_AUDIO, M_PERISTIWA, M_TUTUP };
static MessageBufferHandle_t antre;
static volatile bool penulis_sibuk = false;  // ada berkas terbuka
static volatile uint32_t hilang = 0;          // bingkai yang dibuang karena antrean penuh

static bool kirim(Jenis j, const void *p, size_t n, TickType_t tunggu = 0) {
  static uint8_t buf[FRAME_N * 4 + 1];
  if (n + 1 > sizeof(buf)) return false;
  buf[0] = j;
  memcpy(buf + 1, p, n);
  return xMessageBufferSend(antre, buf, n + 1, tunggu) == n + 1;
}
static bool kirim_teks(Jenis j, const String &s) { return kirim(j, s.c_str(), s.length(), pdMS_TO_TICKS(200)); }

static void tulis_header(File &f, uint32_t data_bytes) {
  uint8_t h[44];
  auto u32 = [&](int o, uint32_t v) { h[o] = v; h[o + 1] = v >> 8; h[o + 2] = v >> 16; h[o + 3] = v >> 24; };
  auto u16 = [&](int o, uint16_t v) { h[o] = v; h[o + 1] = v >> 8; };
  memcpy(h, "RIFF", 4);
  u32(4, 36 + data_bytes);
  memcpy(h + 8, "WAVEfmt ", 8);
  u32(16, 16);
  u16(20, 1);              // PCM
  u16(22, 2);              // stereo
  u32(24, FS_HZ);
  u32(28, FS_HZ * 4);
  u16(32, 4);
  u16(34, 16);
  memcpy(h + 36, "data", 4);
  u32(40, data_bytes);
  f.seek(0);
  f.write(h, 44);
}

static void task_penulis(void *) {
  static uint8_t msg[FRAME_N * 4 + 1];
  static uint8_t blok[16384];  // tulis ke kartu per 16 KB: jauh lebih cepat dari per bingkai
  size_t isi = 0;
  File wav;
  char nama[32] = {0};
  uint32_t data_bytes = 0, t_flush = 0;

  auto tambah_baris = [&](const uint8_t *p, size_t n) {
    char side[32];
    strncpy(side, nama, sizeof(side));
    strcpy(strrchr(side, '.'), ".jsonl");
    File s = SD.open(side, FILE_APPEND);
    if (s) {
      s.write(p, n);
      s.write('\n');
      s.close();
    }
  };
  auto kosongkan = [&]() {
    if (isi && wav) {
      wav.write(blok, isi);
      data_bytes += isi;
    }
    isi = 0;
  };

  for (;;) {
    size_t n = xMessageBufferReceive(antre, msg, sizeof(msg), pdMS_TO_TICKS(500));
    if (n > 0) {
      uint8_t j = msg[0];
      const uint8_t *p = msg + 1;
      n -= 1;
      if (j == M_BUKA) {
        // payload: 4 byte nomor berkas + json "mulai"
        uint32_t no;
        memcpy(&no, p, 4);
        snprintf(nama, sizeof(nama), "/REKAMAN/R%05u.wav", (unsigned)no);
        wav = SD.open(nama, FILE_WRITE);
        data_bytes = 0;
        isi = 0;
        if (wav) {
          tulis_header(wav, 0);
          tambah_baris(p + 4, n - 4);
          penulis_sibuk = true;
        }
        t_flush = millis();
      } else if (j == M_AUDIO && wav) {
        if (isi + n > sizeof(blok)) kosongkan();
        memcpy(blok + isi, p, n);
        isi += n;
      } else if (j == M_PERISTIWA && wav) {
        tambah_baris(p, n);
      } else if (j == M_TUTUP && wav) {
        kosongkan();
        tulis_header(wav, data_bytes);
        wav.close();
        tambah_baris(p, n);
        penulis_sibuk = false;
      }
    }
    if (wav && millis() - t_flush > FLUSH_MS) {
      kosongkan();
      tulis_header(wav, data_bytes);  // berkas selalu sah walau listrik putus
      wav.seek(44 + data_bytes);
      wav.flush();
      t_flush = millis();
    }
  }
}

// ---------------------------------------------------------------- audio

static int16_t cincin[(PREROLL_MS * FS_HZ / 1000) * 2];
static const uint32_t CINCIN_N = (PREROLL_MS * FS_HZ / 1000);  // bingkai stereo
static uint32_t cincin_pos = 0;
static bool cincin_penuh = false;

static void i2s_mulai() {
  i2s_config_t c = {};
  c.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX);
  c.sample_rate = FS_HZ;
  c.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
  c.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  c.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  c.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
  c.dma_buf_count = 8;
  c.dma_buf_len = 512;  // 8 x 512 bingkai = 256 ms cadangan
  c.use_apll = false;
  i2s_pin_config_t p = {};
  p.mck_io_num = I2S_PIN_NO_CHANGE;
  p.bck_io_num = PIN_I2S_SCK;
  p.ws_io_num = PIN_I2S_WS;
  p.data_out_num = I2S_PIN_NO_CHANGE;
  p.data_in_num = PIN_I2S_SD;
  i2s_driver_install(I2S_NUM_0, &c, 0, nullptr);
  i2s_set_pin(I2S_NUM_0, &p);
  i2s_zero_dma_buffer(I2S_NUM_0);
}

// Baca satu bingkai 20 ms. stereo: FRAME_N x [kiri, kanan], mono: rata-rata untuk VAD.
static bool baca_bingkai(int16_t *stereo, int16_t *mono) {
  static int32_t raw[FRAME_N * 2];
  static float dc_x[2] = {0, 0}, dc_y[2] = {0, 0};
  size_t got = 0;
  if (i2s_read(I2S_NUM_0, raw, sizeof(raw), &got, pdMS_TO_TICKS(100)) != ESP_OK || got != sizeof(raw)) return false;
  const int shift = 16 - cfg.penguatan_db / 6;   // INMP441: 24 bit di 32 bit, rata kiri
  for (int i = 0; i < FRAME_N; i++) {
    for (int ch = 0; ch < 2; ch++) {
      float x = (float)(raw[2 * i + ch] >> shift);
      float y = x - dc_x[ch] + 0.995f * dc_y[ch];  // buang DC
      dc_x[ch] = x;
      dc_y[ch] = y;
      int32_t v = (int32_t)lrintf(y);
      stereo[2 * i + ch] = (int16_t)constrain(v, -32768, 32767);
    }
    mono[i] = (int16_t)(((int32_t)stereo[2 * i] + stereo[2 * i + 1]) / 2);
  }
  return true;
}

// ---------------------------------------------------------------- LED, baterai

static void led(int persen) { ledcWrite(0, persen * 255 / 100); }

static int baterai_mv() {
  uint32_t s = 0;
  for (int i = 0; i < 8; i++) s += analogReadMilliVolts(PIN_BAT);
  return (int)(s / 8) * 2;
}

// ---------------------------------------------------------------- USB flashdisk

static USBMSC msc;
static volatile bool usb_host = false;     // komputer sudah mengenali perangkat
static volatile bool usb_lepas = false;
static bool mode_sambung = false;

static int32_t msc_baca(uint32_t lba, uint32_t offset, void *buf, uint32_t n) {
  uint32_t ss = SD.sectorSize();
  for (uint32_t i = 0; i < n / ss; i++)
    if (!SD.readRAW((uint8_t *)buf + i * ss, lba + i)) return -1;
  return n;
}
static int32_t msc_tulis(uint32_t lba, uint32_t offset, uint8_t *buf, uint32_t n) {
  uint32_t ss = SD.sectorSize();
  for (uint32_t i = 0; i < n / ss; i++)
    if (!SD.writeRAW(buf + i * ss, lba + i)) return -1;
  return n;
}
static bool msc_startstop(uint8_t, bool start, bool eject) {
  if (eject && !start) usb_lepas = true;  // "Eject" di komputer
  return true;
}
static void usb_peristiwa(void *, esp_event_base_t base, int32_t id, void *) {
  if (base != ARDUINO_USB_EVENTS) return;
  if (id == ARDUINO_USB_STARTED_EVENT) usb_host = true;
  else if (id == ARDUINO_USB_STOPPED_EVENT || id == ARDUINO_USB_SUSPEND_EVENT) usb_lepas = true;
}

// ---------------------------------------------------------------- keadaan

enum Keadaan { DENGAR, REKAM, SAMBUNG };
static Keadaan keadaan = DENGAR;
static vad::Vad detektor;
static tombol::Tombol btn;
static bool jeda = false;
static uint32_t t_jeda = 0;
static uint32_t bingkai_berkas = 0;   // posisi audio di berkas, dalam bingkai 20 ms
static uint32_t diam_bingkai = 0;
static uint32_t bicara_beruntun = 0;
static uint32_t t_suara_terakhir = 0;
static uint32_t t_tanda = 0;
static int bat_mv = 4000, bat_rendah = 0;

static String detik_str() { return String(bingkai_berkas * FRAME_N / (float)FS_HZ, 2); }

static uint32_t cari_nomor() {
  uint32_t maks = 0;
  File d = SD.open("/REKAMAN");
  if (!d) {
    SD.mkdir("/REKAMAN");
    return 1;
  }
  for (File f = d.openNextFile(); f; f = d.openNextFile()) {
    const char *n = strrchr(f.name(), '/');
    n = n ? n + 1 : f.name();
    if (n[0] == 'R') maks = max(maks, (uint32_t)atoi(n + 1));
    f.close();
  }
  d.close();
  return maks + 1;
}

static void mulai_rekam(const char *pemicu) {
  if (nomor_berikut == 0) nomor_berikut = cari_nomor();
  uint32_t no = nomor_berikut++;
  time_t now = time(nullptr);
  String j = String("{\"v\":1,\"jenis\":\"mulai\",\"epoch\":") + (jam_pasti ? (long)now : 0) +
             ",\"waktu_pasti\":" + (jam_pasti ? "true" : "false") + ",\"fs\":" + FS_HZ +
             ",\"kanal\":2,\"jarak_mm\":" + cfg.jarak_mm + ",\"tukar\":" + (cfg.tukar ? "true" : "false") +
             ",\"penguatan\":" + cfg.penguatan_db + ",\"fw\":\"" SIMAK_FW_VERSION "\",\"bat\":" +
             String(bat_mv / 1000.0f, 2) + ",\"pemicu\":\"" + pemicu + "\"}";
  static uint8_t m[1 + 4 + 300];  // jenis + nomor berkas + json
  size_t n = min((size_t)j.length(), (size_t)300);
  m[0] = M_BUKA;
  memcpy(m + 1, &no, 4);
  memcpy(m + 5, j.c_str(), n);
  xMessageBufferSend(antre, m, n + 5, pdMS_TO_TICKS(500));
  bingkai_berkas = 0;
  // isi cincin: suara sebelum pemicu, terlama dulu
  uint32_t cnt = cincin_penuh ? CINCIN_N : cincin_pos;
  uint32_t start = cincin_penuh ? cincin_pos : 0;
  for (uint32_t done = 0; done < cnt; done += FRAME_N) {
    uint32_t i = (start + done) % CINCIN_N;
    if (i + FRAME_N > CINCIN_N) i = 0;
    if (!kirim(M_AUDIO, &cincin[2 * i], FRAME_N * 4, pdMS_TO_TICKS(50))) hilang++;
    bingkai_berkas++;
  }
  diam_bingkai = 0;
  keadaan = REKAM;
  Serial.printf("REKAM R%05u (%s)\n", (unsigned)no, pemicu);
}

static void selesai_rekam(const char *alasan) {
  if (keadaan != REKAM) return;
  String j = String("{\"jenis\":\"selesai\",\"s\":") + detik_str() + ",\"alasan\":\"" + alasan + "\",\"hilang\":" +
             (unsigned)hilang + ",\"bat\":" + String(bat_mv / 1000.0f, 2) + "}";
  kirim_teks(M_TUTUP, j);
  hilang = 0;
  keadaan = DENGAR;
  Serial.printf("SELESAI (%s)\n", alasan);
}

static void tandai(const char *k) {
  if (keadaan != REKAM) return;
  kirim_teks(M_PERISTIWA, String("{\"jenis\":\"tanda\",\"s\":") + detik_str() + ",\"k\":\"" + k + "\"}");
  t_tanda = millis();
}

static void tunggu_penulis() {
  for (int i = 0; i < 100 && (penulis_sibuk || xMessageBufferIsEmpty(antre) == pdFALSE); i++) delay(20);
}

static void tidur(const char *alasan) {
  selesai_rekam(alasan);
  tunggu_penulis();
  Serial.printf("TIDUR (%s)\n", alasan);
  for (int i = 0; i < 2; i++) {  // dua kedip pelan: pamit
    led(40);
    delay(250);
    led(0);
    delay(250);
  }
  i2s_driver_uninstall(I2S_NUM_0);
  SD.end();
  rtc_gpio_pullup_en((gpio_num_t)PIN_TOMBOL);
  rtc_gpio_pulldown_dis((gpio_num_t)PIN_TOMBOL);
  esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_TOMBOL, 0);
  esp_deep_sleep_start();
}

static void masuk_sambung() {
  selesai_rekam("usb");
  tunggu_penulis();
  mode_sambung = true;
  keadaan = SAMBUNG;
  msc.mediaPresent(true);  // mulai sekarang hanya komputer yang menyentuh kartu
  Serial.println("SAMBUNG: kartu tampil sebagai flashdisk");
}

// ---------------------------------------------------------------- perintah serial

static void perintah_serial() {
  static String in;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') {
      if (in.length() < 64) in += c;
      continue;
    }
    in.trim();
    if (in == "INFO") {
      Serial.printf("{\"fw\":\"%s\",\"keadaan\":%d,\"jam_pasti\":%s,\"epoch\":%ld,\"bat_mv\":%d,\"rtc\":%s,"
                    "\"mode\":\"%s\",\"penguatan\":%d,\"berikut\":%u,\"sd_mb\":%u}\n",
                    SIMAK_FW_VERSION, keadaan, jam_pasti ? "true" : "false", (long)time(nullptr), bat_mv,
                    ada_rtc ? "true" : "false", cfg.otomatis ? "otomatis" : "manual", cfg.penguatan_db,
                    (unsigned)nomor_berikut, (unsigned)(SD.cardSize() >> 20));
    } else if (in.startsWith("TIME ")) {
      setel_jam(in.substring(5).toInt());
      Serial.println("OK");
    } else if (in == "REC" && keadaan == DENGAR) {
      mulai_rekam("serial");
    } else if (in == "STOP") {
      selesai_rekam("serial");
    } else if (in == "MARK") {
      tandai("penting");
    } else if (in.length()) {
      Serial.println("? INFO | TIME <epoch> | REC | STOP | MARK");
    }
    in = "";
  }
}

// ---------------------------------------------------------------- setup / loop

void setup() {
  setCpuFrequencyMhz(80);
  pinMode(PIN_TOMBOL, INPUT_PULLUP);
  ledcSetup(0, 2000, 8);
  ledcAttachPin(PIN_LED, 0);
  led(0);
  analogSetPinAttenuation(PIN_BAT, ADC_11db);

  SPI.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, PIN_SD_CS);
  bool sd_ok = SD.begin(PIN_SD_CS, SPI, 20000000);

  // USB: CDC (Serial) + flashdisk. Kartu baru "dimasukkan" setelah rekaman ditutup.
  if (sd_ok) {
    msc.vendorID("SIMAK");
    msc.productID("Perekam Rapat");
    msc.productRevision("0.1");
    msc.onRead(msc_baca);
    msc.onWrite(msc_tulis);
    msc.onStartStop(msc_startstop);
    msc.mediaPresent(false);
    msc.begin(SD.numSectors(), SD.sectorSize());
  }
  USB.onEvent(usb_peristiwa);
  Serial.begin(115200);
  USB.begin();

  if (!sd_ok) {  // tanpa kartu tidak ada gunanya: kedip cepat terus
    for (;;) {
      led(60);
      delay(100);
      led(0);
      delay(100);
      if (Serial) Serial.println("KARTU SD tidak terbaca");
    }
  }
  baca_pengaturan();
  siapkan_jam();
  if (!SD.exists("/REKAMAN")) SD.mkdir("/REKAMAN");
  if (nomor_berikut == 0) nomor_berikut = cari_nomor();

  antre = xMessageBufferCreate(MSGBUF_BYTES);
  xTaskCreatePinnedToCore(task_penulis, "penulis", 6144, nullptr, 5, nullptr, 0);

  detektor.set(cfg.kepekaan);
  i2s_mulai();
  bat_mv = baterai_mv();
  t_suara_terakhir = millis();

  // bangun karena tombol ditekan: anggap pengguna ingin merekam sekarang
  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0) {
    while (digitalRead(PIN_TOMBOL) == LOW) delay(10);
    led(cfg.led);
    delay(150);
  }
}

void loop() {
  static int16_t stereo[FRAME_N * 2], mono[FRAME_N];
  uint32_t now = millis();

  perintah_serial();

  if (keadaan == SAMBUNG) {
    led((now / 20) % 100 < 50 ? (now / 20) % 50 : 50 - (now / 20) % 50);  // bernapas
    if (usb_lepas) {
      delay(500);
      ESP.restart();
    }
    delay(20);
    return;
  }
  if (usb_host && !mode_sambung) masuk_sambung();

  if (!baca_bingkai(stereo, mono)) return;

  // cincin pre-roll
  memcpy(&cincin[2 * cincin_pos], stereo, sizeof(stereo));
  cincin_pos += FRAME_N;
  if (cincin_pos + FRAME_N > CINCIN_N) {
    cincin_pos = 0;
    cincin_penuh = true;
  }

  uint8_t v = jeda ? 0 : detektor.frame(mono);
  bool bicara = v & 2;
  bicara_beruntun = bicara ? bicara_beruntun + 1 : 0;
  if (bicara) t_suara_terakhir = now;

  // tombol
  switch (btn.update(now, digitalRead(PIN_TOMBOL) == LOW)) {
    case tombol::KETUK:
      if (keadaan == REKAM) tandai("penting");
      else if (!jeda) mulai_rekam("tombol");
      break;
    case tombol::KETUK2:
      if (keadaan == REKAM) tandai("tugas");
      else if (!jeda) mulai_rekam("tombol");
      break;
    case tombol::TAHAN:
      jeda = !jeda;
      if (jeda) {
        t_jeda = now;
        if (keadaan == REKAM) kirim_teks(M_PERISTIWA, String("{\"jenis\":\"jeda\",\"s\":") + detik_str() + "}");
      } else {
        if (keadaan == REKAM)
          kirim_teks(M_PERISTIWA, String("{\"jenis\":\"lanjut\",\"s\":") + detik_str() +
                                      ",\"dur\":" + String((now - t_jeda) / 1000.0f, 1) + "}");
        detektor.reset();
      }
      break;
    case tombol::TAHAN_LAMA:
      tidur("tombol");
      break;
    default:
      break;
  }

  // rekam
  if (keadaan == DENGAR && cfg.otomatis && !jeda && bicara_beruntun >= START_FRAMES) mulai_rekam("suara");
  if (keadaan == REKAM) {
    if (!jeda) {
      if (!kirim(M_AUDIO, stereo, sizeof(stereo))) hilang++;
      bingkai_berkas++;
      diam_bingkai = bicara ? 0 : diam_bingkai + 1;
      if (diam_bingkai * FRAME_N >= (uint32_t)cfg.diam_berhenti_s * FS_HZ) selesai_rekam("hening");
      else if (bingkai_berkas * FRAME_N >= (uint32_t)MAX_FILE_S * FS_HZ) {
        selesai_rekam("panjang");
        mulai_rekam("lanjutan");
      }
    } else if (now - t_jeda > (uint32_t)cfg.diam_berhenti_s * 1000 * 5) {
      selesai_rekam("jeda");  // jeda privasi yang sangat lama menutup berkas
    }
  }

  // baterai tiap ±2 s
  if ((now / 20) % 100 == 0) {
    bat_mv = baterai_mv();
    bat_rendah = (bat_mv > 1000 && bat_mv < BAT_KOSONG_MV) ? bat_rendah + 1 : 0;
    if (bat_rendah >= 5) {
      for (int i = 0; i < 3; i++) {
        led(80);
        delay(80);
        led(0);
        delay(120);
      }
      tidur("baterai");
    }
  }

  // tidur otomatis setelah lama tanpa suara
  if (keadaan == DENGAR && cfg.tidur_menit > 0 && !usb_host &&
      now - t_suara_terakhir > (uint32_t)cfg.tidur_menit * 60000UL)
    tidur("sepi");

  // LED: merekam = menyala tetap (tanda untuk semua orang), mendengar = kedip singkat tiap 4 s,
  // jeda = dua kedip tiap 2 s, baru menandai = kedip ganda terang
  int l = 0;
  if (now - t_tanda < 400) l = ((now - t_tanda) / 100) % 2 ? 0 : 100;
  else if (jeda) l = (now % 2000 < 80 || (now % 2000 > 200 && now % 2000 < 280)) ? cfg.led : 0;
  else if (keadaan == REKAM) l = cfg.led;
  else l = (now % 4000 < 40) ? cfg.led / 2 + 5 : 0;
  led(l);
}
