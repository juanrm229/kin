#include "toolstore.h"

#include <LittleFS.h>

#include "world.h"

namespace toolstore {

static const char* FILE_NAME = "/tools.bin";
static const char* FILE_TMP = "/tools.tmp";
static tools::State T;
static bool dirty = false;

tools::State& get() { return T; }
void touch() { dirty = true; }

static uint32_t crc32(const uint8_t* p, size_t n) {
  uint32_t c = 0xFFFFFFFF;
  while (n--) {
    c ^= *p++;
    for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320 & (0u - (c & 1)));
  }
  return ~c;
}

void begin(uint32_t now) {
  bool ok = false;
  File f = LittleFS.open(FILE_NAME, "r");
  if (f) {
    uint32_t crc = 0;
    ok = f.read((uint8_t*)&T, sizeof T) == sizeof T && f.read((uint8_t*)&crc, 4) == 4 && T.magic == tools::TOOLS_MAGIC &&
         T.version == tools::TOOLS_VERSION && T.size == sizeof T && crc == crc32((const uint8_t*)&T, sizeof T);
    f.close();
  }
  if (!ok) { tools::newTools(T); dirty = true; }
  if (!T.lastPress) { T.lastPress = now; dirty = true; }
}

void saveIfDirty() {
  if (!dirty) return;
  File f = LittleFS.open(FILE_TMP, "w");
  if (!f) return;
  uint32_t crc = crc32((const uint8_t*)&T, sizeof T);
  bool ok = f.write((const uint8_t*)&T, sizeof T) == sizeof T && f.write((const uint8_t*)&crc, 4) == 4;
  f.close();
  if (!ok) return;
  LittleFS.remove(FILE_NAME);
  if (LittleFS.rename(FILE_TMP, FILE_NAME)) dirty = false;
}

void pressed(uint32_t now) {
  if (T.lastPress != now) { T.lastPress = now; dirty = true; }
}

void wipe() {
  LittleFS.remove(FILE_NAME);
  LittleFS.remove(FILE_TMP);
  tools::newTools(T);
  dirty = true;
}

// ---------- JSON out ----------
static void jstr(const char* key, const char* s, bool comma = true) {
  Serial.printf("\"%s\":\"", key);
  for (; *s; s++) {
    if (*s == '"' || *s == '\\') Serial.write('\\');
    Serial.write(*s);
  }
  Serial.print(comma ? "\"," : "\"");
}
static void dateOut(int32_t D) {
  int y, m, d;
  kin::dateOf(D, &y, &m, &d);
  Serial.printf("\"%04d-%02d-%02d\"", y, m, d);
}

static void printTools(uint32_t now) {
  int32_t D = (int32_t)kin::dayOf(now);
  Serial.print("{");
  jstr("name", T.name); jstr("tag", T.tag); jstr("wa", T.wa); jstr("ig", T.ig); jstr("msg", T.msg); jstr("key", T.key);
  Serial.printf("\"lostHours\":%u,", T.lostHours);
  jstr("qrCard", T.qrCard); jstr("qrQris", T.qrQris); jstr("city", T.city);
  Serial.printf("\"lat\":%.4f,\"lon\":%.4f,\"tz\":%d,\"hijriAdj\":%d,\"face\":%u,\"lost\":%s,", T.lat, T.lon, T.tz, T.hijriAdj, T.face,
                T.lost ? "true" : "false");
  Serial.print("\"books\":[");
  for (int i = 0; i < T.nbooks; i++) {
    const tools::Book& b = T.books[i];
    Serial.print(i ? ",{" : "{");
    jstr("title", b.title);
    Serial.printf("\"total\":%u,\"page\":%u,\"done\":", b.total, b.page);
    if (b.done >= 0) dateOut(b.done); else Serial.print("null");
    Serial.print("}");
  }
  Serial.printf("],\"finished\":%u,\"streak\":%d,\"pace\":%d,\"log\":[", T.finished, tools::streak(T, D), tools::pace(T, D));
  uint16_t w[tools::LOG_DAYS];
  tools::logWindow(T, D, w);
  for (int i = 0; i < tools::LOG_DAYS; i++) Serial.printf(i ? ",%u" : "%u", w[i]);
  Serial.print("],\"people\":[");
  for (int i = 0; i < T.npeople; i++) {
    Serial.print(i ? ",{" : "{");
    jstr("name", T.people[i].name);
    Serial.printf("\"since\":%d,\"n\":%u}", tools::daysSince(T.people[i], D), T.people[i].n);
  }
  Serial.print("],\"dates\":[");
  for (int i = 0; i < T.ndates; i++) {
    Serial.print(i ? ",{" : "{");
    jstr("label", T.dates[i].label);
    Serial.print("\"date\":");
    dateOut(T.dates[i].day);
    Serial.printf(",\"yearly\":%s}", T.dates[i].yearly ? "true" : "false");
  }
  Serial.print("],\"friends\":[");
  for (int i = 0; i < T.nfriends; i++) {
    const tools::Friend& f = T.friends[i];
    Serial.print(i ? ",{" : "{");
    jstr("name", f.name); jstr("handle", f.handle); jstr("reading", f.reading);
    Serial.print("\"met\":");
    dateOut(f.day);
    Serial.print("}");
  }
  Serial.printf("],\"rows\":{\"sapa\":%u,\"temu\":%u,\"makna\":%u,\"baca\":%u},\"makna\":[%u,%u,%u]}\n", T.counts[0], T.counts[1],
                T.counts[2], T.counts[3], T.makna[0], T.makna[1], T.makna[2]);
}

// ---------- parsing ----------
static const char* after(const char* cmd, const char* word) {  // "WORD rest" -> "rest", else null
  size_t n = strlen(word);
  if (strncmp(cmd, word, n)) return nullptr;
  if (cmd[n] == 0) return cmd + n;
  if (cmd[n] != ' ') return nullptr;
  return cmd + n + 1;
}
static bool num(const char* s, long* out, const char** rest = nullptr) {
  char* end;
  long v = strtol(s, &end, 10);
  if (end == s) return false;
  *out = v;
  while (*end == ' ') end++;
  if (rest) *rest = end;
  else if (*end) return false;
  return true;
}
static bool dateIn(const char* s, int32_t* D, const char** rest) {
  int y, m, d, n = 0;
  if (sscanf(s, "%d-%d-%d%n", &y, &m, &d, &n) < 3 || m < 1 || m > 12 || d < 1 || d > 31) return false;
  *D = (int32_t)(kin::minutesFrom(y < 2026 ? 2026 : y, m, d, 0, 0) / 1440);
  s += n;
  while (*s == ' ') s++;
  *rest = s;
  return true;
}
static void ok() { Serial.println("OK"); }
static void err(const char* why) { Serial.printf("ERR %s\n", why); }

static bool setField(const char* key, const char* v) {
#define TEXT(K, F) if (!strcmp(key, K)) { tools::copyAscii(T.F, sizeof T.F, v); return true; }
  TEXT("NAMA", name) TEXT("TAG", tag) TEXT("WA", wa) TEXT("IG", ig) TEXT("PESAN", msg) TEXT("KOTA", city)
#undef TEXT
  long n;
  if (!strcmp(key, "KUNCI")) {
    size_t len = strlen(v);
    if (len < 3 || len > 8 || strspn(v, "ABC") != len) { err("kunci 3-8 huruf A, B, atau C"); return false; }
    strcpy(T.key, v);
    return true;
  }
  if (!strcmp(key, "HILANG_JAM")) {
    if (!num(v, &n) || n < 0 || n > 240) { err("HILANG_JAM 0-240 (0 = mati)"); return false; }
    T.lostHours = (uint8_t)n;
    return true;
  }
  if (!strcmp(key, "LAT") || !strcmp(key, "LON")) {
    char* end;
    double x = strtod(v, &end);
    bool lat = key[1] == 'A';
    if (end == v || x < (lat ? -60 : -180) || x > (lat ? 60 : 180)) { err("angka koordinat tidak masuk akal"); return false; }
    (lat ? T.lat : T.lon) = x;
    return true;
  }
  if (!strcmp(key, "TZ")) {
    if (!num(v, &n) || n < -12 || n > 14) { err("TZ -12..14 (WIB 7, WITA 8, WIT 9)"); return false; }
    T.tz = (int8_t)n;
    return true;
  }
  if (!strcmp(key, "HIJRI")) {
    if (!num(v, &n) || n < -2 || n > 2) { err("HIJRI -2..2"); return false; }
    T.hijriAdj = (int8_t)n;
    return true;
  }
  if (!strcmp(key, "WAJAH")) {
    static const char* const F[4] = {"KAMAR", "KARTU", "QRIS", "WAKTU"};
    for (int i = 0; i < 4; i++)
      if (!strcmp(v, F[i])) { T.face = (uint8_t)i; return true; }
    err("WAJAH KAMAR|KARTU|QRIS|WAKTU");
    return false;
  }
  err("SET NAMA|TAG|WA|IG|PESAN|KUNCI|HILANG_JAM|KOTA|LAT|LON|TZ|HIJRI|WAJAH <isi>");
  return false;
}

void help(Print& out) {
  out.println("Alat Saku: ALAT | SET <NAMA|TAG|WA|IG|PESAN|KUNCI|HILANG_JAM|KOTA|LAT|LON|TZ|HIJRI|WAJAH> <isi>");
  out.println("  QR KARTU|QRIS <isi> | BUKU TAMBAH <hal> <judul> | BUKU <i> HAL <n> | BUKU <i> HAPUS");
  out.println("  TEMAN <i> <nama> | TEMAN JUMLAH <n> | TANGGAL <i> <YYYY-MM-DD> <T|Y> <nama> | TANGGAL JUMLAH <n>");
  out.println("  HILANG YA|TIDAK | ALAT KOSONG YA");
}

bool command(const char* cmd, uint32_t now, bool* redraw) {
  const char* r;
  long n;
  int32_t D = (int32_t)kin::dayOf(now);
  if (!strcmp(cmd, "ALAT")) { printTools(now); return true; }
  if (!strcmp(cmd, "ALAT KOSONG YA")) { wipe(); T.lastPress = now; ok(); *redraw = true; return true; }

  if ((r = after(cmd, "SET"))) {
    char key[12] = "";
    int k = 0;
    while (*r && *r != ' ' && k < 11) key[k++] = *r++;
    key[k] = 0;
    while (*r == ' ') r++;
    if (setField(key, r)) { dirty = true; *redraw = true; ok(); }
    return true;
  }

  if ((r = after(cmd, "QR"))) {
    char* dst = nullptr;
    size_t cap = 0;
    if (const char* v = after(r, "KARTU")) { dst = T.qrCard; cap = sizeof T.qrCard; r = v; }
    else if (const char* v2 = after(r, "QRIS")) { dst = T.qrQris; cap = sizeof T.qrQris; r = v2; }
    if (!dst) { err("QR KARTU|QRIS <isi>"); return true; }
    if (strlen(r) >= cap) { err("isi QR terlalu panjang"); return true; }
    static tools::Qr q;
    if (*r && !tools::qrEncode(r, q)) { err("isi QR tidak bisa dibuat (hanya ASCII)"); return true; }
    tools::copyAscii(dst, cap, r);
    dirty = true;
    *redraw = true;
    if (*r) Serial.printf("OK versi %u, ecc %c\n", q.version, q.ecc);
    else ok();
    return true;
  }

  if ((r = after(cmd, "BUKU"))) {
    const char* v;
    if ((v = after(r, "TAMBAH"))) {
      if (!num(v, &n, &v) || n < 1 || !*v) { err("BUKU TAMBAH <jumlah halaman> <judul>"); return true; }
      if (!tools::addBook(T, v, (int)n)) { err("rak buku penuh (6) atau judul kosong"); return true; }
      dirty = true; *redraw = true; ok();
      return true;
    }
    if (!num(r, &n, &v) || n < 0 || n >= T.nbooks) { err("nomor buku tidak ada"); return true; }
    int i = (int)n;
    if (!strcmp(v, "HAPUS")) {
      memmove(&T.books[i], &T.books[i + 1], (T.nbooks - i - 1) * sizeof(tools::Book));
      T.nbooks--;
      dirty = true; *redraw = true; ok();
      return true;
    }
    if ((v = after(v, "HAL")) && num(v, &n) && n >= 0) {
      tools::Book& b = T.books[i];
      if (n > b.page && b.done < 0) tools::readPages(T, D, i, (int)(n - b.page));
      else if (n < b.page) { b.page = (uint16_t)n; if (b.done >= 0 && n < b.total) { b.done = -1; if (T.finished) T.finished--; } }
      dirty = true; *redraw = true; ok();
      return true;
    }
    err("BUKU <i> HAL <halaman> | BUKU <i> HAPUS");
    return true;
  }

  if ((r = after(cmd, "TEMAN"))) {
    const char* v;
    if ((v = after(r, "JUMLAH"))) {
      if (!num(v, &n) || n < 0 || n > T.npeople) { err("TEMAN JUMLAH <n>"); return true; }
      T.npeople = (uint8_t)n;
      dirty = true; ok();
      return true;
    }
    if (!num(r, &n, &v) || n < 0 || n >= tools::MAX_PEOPLE || n > T.npeople || !*v) { err("TEMAN <0-11> <nama>"); return true; }
    tools::Person& p = T.people[n];
    char name[sizeof p.name];
    tools::copyAscii(name, sizeof name, v);
    if (n == T.npeople || strcmp(p.name, name)) { strcpy(p.name, name); p.last = -1; p.n = 0; }
    if (n == T.npeople) T.npeople++;
    dirty = true; ok();
    return true;
  }

  if ((r = after(cmd, "TANGGAL"))) {
    const char* v;
    if ((v = after(r, "JUMLAH"))) {
      if (!num(v, &n) || n < 0 || n > T.ndates) { err("TANGGAL JUMLAH <n>"); return true; }
      T.ndates = (uint8_t)n;
      dirty = true; *redraw = true; ok();
      return true;
    }
    int32_t day;
    if (!num(r, &n, &v) || n < 0 || n >= tools::MAX_DATES || n > T.ndates || !dateIn(v, &day, &v) || (*v != 'T' && *v != 'Y') ||
        v[1] != ' ' || !v[2]) {
      err("TANGGAL <0-3> <YYYY-MM-DD> <T|Y> <nama>  (Y = tiap tahun)");
      return true;
    }
    tools::DateMark& d = T.dates[n];
    d.day = day;
    d.yearly = *v == 'Y';
    tools::copyAscii(d.label, sizeof d.label, v + 2);
    if (n == T.ndates) T.ndates++;
    dirty = true; *redraw = true; ok();
    return true;
  }

  if ((r = after(cmd, "HILANG"))) {
    if (!strcmp(r, "YA")) {
      if (!tools::hasContact(T)) { err("isi WA atau IG dulu"); return true; }
      tools::setLost(T, now, true);
    } else if (!strcmp(r, "TIDAK")) {
      tools::setLost(T, now, false);
      T.lastPress = now;
    } else { err("HILANG YA|TIDAK"); return true; }
    dirty = true; *redraw = true; ok();
    return true;
  }
  return false;
}

}  // namespace toolstore
