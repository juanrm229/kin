// Port of web/tools.js. Keep the two in step: tests/tools.test.mjs and
// firmware/test/test_tools compare them through firmware/test/test_tools/vectors.h.
#include "tools.h"

#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "world.h"

namespace tools {

// ---------- helpers ----------
static int32_t fdiv(int32_t a, int32_t b) { int32_t q = a / b; return (a % b != 0 && ((a < 0) != (b < 0))) ? q - 1 : q; }
static int32_t imod(int32_t a, int32_t b) { int32_t r = a % b; return r < 0 ? r + b : r; }

void copyAscii(char* dst, size_t n, const char* src) {
  size_t k = 0;
  // skip leading spaces, like String.trim()
  while (src && *src == ' ') src++;
  for (; src && *src && k + 1 < n; src++) {
    unsigned char c = (unsigned char)*src;
    if (c >= 32 && c <= 126) dst[k++] = (char)c;
  }
  while (k && dst[k - 1] == ' ') k--;
  dst[k] = 0;
}

void newTools(State& T) {
  memset(&T, 0, sizeof T);
  T.magic = TOOLS_MAGIC;
  T.version = TOOLS_VERSION;
  T.size = sizeof(State);
  strcpy(T.msg, "Ada hadiah kecil untukmu.");
  strcpy(T.key, "ABCB");
  T.lostHours = 72;
  strcpy(T.city, "Jakarta");
  T.lat = -6.2088;
  T.lon = 106.8456;
  T.tz = 7;
  T.logDay = -1;
  T.sapaDay = -1;
  T.maknaDay = -1;
}

// ---------- calendar ----------
const char* const DAY_NAMES[7] = {"Minggu", "Senin", "Selasa", "Rabu", "Kamis", "Jumat", "Sabtu"};
const char* const PASARAN[5] = {"Legi", "Pahing", "Pon", "Wage", "Kliwon"};
const char* const MONTHS[12] = {"Jan", "Feb", "Mar", "Apr", "Mei", "Jun", "Jul", "Agu", "Sep", "Okt", "Nov", "Des"};
const char* const HIJRI_MONTHS[12] = {"Muharram", "Safar", "Rabiul Awal", "Rabiul Akhir", "Jumadil Awal", "Jumadil Akhir",
                                      "Rajab", "Syaban", "Ramadan", "Syawal", "Zulkaidah", "Zulhijah"};
static const int32_t JDN_EPOCH = 2461042;  // 2026-01-01
static const int32_t JDN_LEGI = 2431685;   // 1945-08-17, Jumat Legi
static const int32_t HIJRI_EPOCH = 1948440;

static int32_t jdnOf(int32_t D) { return D + JDN_EPOCH; }
int weekday(int32_t D) { return imod(D + 4, 7); }
int pasaran(int32_t D) { return imod(jdnOf(D) - JDN_LEGI, 5); }

static int32_t hijriStart(int32_t y, int32_t m) {
  return fdiv(59 * (m - 1) + 1, 2) + (y - 1) * 354 + fdiv(3 + 11 * y, 30) + HIJRI_EPOCH;
}
void hijri(int32_t D, int adj, int* y, int* m, int* d) {
  int32_t j = jdnOf(D) + adj;
  int32_t yy = fdiv(30 * (j - HIJRI_EPOCH) + 10646, 10631);
  int32_t mm = 1;
  while (mm < 12 && j >= hijriStart(yy, mm + 1)) mm++;
  *y = (int)yy;
  *m = (int)mm;
  *d = (int)(j - hijriStart(yy, mm) + 1);
}
void dateText(int32_t D, char* out, size_t n) {
  int y, m, d;
  kin::dateOf(D, &y, &m, &d);
  snprintf(out, n, "%s %s, %d %s %d", DAY_NAMES[weekday(D)], PASARAN[pasaran(D)], d, MONTHS[m - 1], y);
}
void hijriText(int32_t D, int adj, char* out, size_t n) {
  int y, m, d;
  hijri(D, adj, &y, &m, &d);
  snprintf(out, n, "%d %s %d H", d, HIJRI_MONTHS[m - 1], y);
}

// ---------- prayer times ----------
const char* const PRAYER_NAMES[7] = {"Imsak", "Subuh", "Terbit", "Dzuhur", "Ashar", "Maghrib", "Isya"};
static const double RAD = 3.14159265358979323846 / 180.0;
static double fixAngle(double a) { return a - 360.0 * floor(a / 360.0); }
static double fixHour(double a) { return a - 24.0 * floor(a / 24.0); }
struct SunPos { double decl, eqt; };
static SunPos sunPosition(double jd) {
  double D = jd - 2451545.0;
  double g = fixAngle(357.529 + 0.98560028 * D);
  double q = fixAngle(280.459 + 0.98564736 * D);
  double L = fixAngle(q + 1.915 * sin(g * RAD) + 0.020 * sin(2 * g * RAD));
  double e = 23.439 - 0.00000036 * D;
  double RA = atan2(cos(e * RAD) * sin(L * RAD), cos(L * RAD)) / RAD / 15;
  return SunPos{asin(sin(e * RAD) * sin(L * RAD)) / RAD, q / 15 - fixHour(RA)};
}
struct PrayCtx { double jDate, lat; };
static double midDay(const PrayCtx& c, double t) { return fixHour(12 - sunPosition(c.jDate + t / 24).eqt); }
static double angleTime(const PrayCtx& c, double angle, double t, bool ccw) {
  double decl = sunPosition(c.jDate + t / 24).decl;
  double x = (-sin(angle * RAD) - sin(decl * RAD) * sin(c.lat * RAD)) / (cos(decl * RAD) * cos(c.lat * RAD));
  if (x < -1) x = -1;
  if (x > 1) x = 1;
  double h = acos(x) / RAD / 15;
  return midDay(c, t) + (ccw ? -h : h);
}
static double asrTime(const PrayCtx& c, double t) {
  double decl = sunPosition(c.jDate + t / 24).decl;
  double angle = -atan(1 / (1 + tan(fabs(c.lat - decl) * RAD))) / RAD;
  return angleTime(c, angle, t, false);
}
void prayerTimes(int32_t D, double lat, double lon, int tz, int out[7]) {
  int y, m, d;
  kin::dateOf(D, &y, &m, &d);
  if (m <= 2) { y -= 1; m += 12; }
  double A = floor(y / 100.0), B = 2 - A + floor(A / 4);
  PrayCtx c{floor(365.25 * (y + 4716)) + floor(30.6001 * (m + 1)) + d + B - 1524.5 - lon / (15 * 24), lat};
  double shift = tz - lon / 15;
  double h[6] = {angleTime(c, 20, 5, true), angleTime(c, 0.833, 6, true), midDay(c, 12), asrTime(c, 13),
                 angleTime(c, 0.833, 18, false), angleTime(c, 18, 18, false)};
  for (double& x : h) x = (x + shift) * 60;
  auto up = [](double x) { return (int)ceil(x + 2); };
  int subuh = up(h[0]);
  out[0] = subuh - 10;
  out[1] = subuh;
  out[2] = (int)floor(h[1] - 2);
  out[3] = up(h[2]);
  out[4] = up(h[3]);
  out[5] = up(h[4]);
  out[6] = up(h[5]);
}
void hhmm(int minutes, char* out, size_t n) {
  int x = imod(minutes, 1440);
  snprintf(out, n, "%02d.%02d", x / 60, x % 60);
}
int nextPrayer(const int times[7], int m, int* left) {
  static const int order[5] = {1, 3, 4, 5, 6};
  for (int i : order)
    if (times[i] > m) { *left = times[i] - m; return i; }
  *left = times[1] + 1440 - m;
  return 1;
}

// ---------- QR codes ----------
struct EcRow { uint8_t ec, b1, d1, b2, d2; };
static const EcRow QR_L[11] = {{0, 0, 0, 0, 0}, {7, 1, 19, 0, 0}, {10, 1, 34, 0, 0}, {15, 1, 55, 0, 0}, {20, 1, 80, 0, 0},
                               {26, 1, 108, 0, 0}, {18, 2, 68, 0, 0}, {20, 2, 78, 0, 0}, {24, 2, 97, 0, 0}, {30, 2, 116, 0, 0},
                               {18, 2, 68, 2, 69}};
static const EcRow QR_M[11] = {{0, 0, 0, 0, 0}, {10, 1, 16, 0, 0}, {16, 1, 28, 0, 0}, {26, 1, 44, 0, 0}, {18, 2, 32, 0, 0},
                               {24, 2, 43, 0, 0}, {16, 4, 27, 0, 0}, {18, 4, 31, 0, 0}, {22, 2, 38, 2, 39}, {22, 3, 36, 2, 37},
                               {26, 4, 43, 1, 44}};
static const uint8_t QR_ALIGN[11][3] = {{0}, {0}, {6, 18}, {6, 22}, {6, 26}, {6, 30}, {6, 34}, {6, 22, 38}, {6, 24, 42}, {6, 26, 46}, {6, 28, 50}};
static const uint8_t QR_ALIGN_N[11] = {0, 0, 2, 2, 2, 2, 2, 3, 3, 3, 3};
static const char* const ALNUM = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ $%*+-./:";

static int gfMul(int a, int b) {
  int r = 0;
  for (int i = 7; i >= 0; i--) {
    r = (r << 1) ^ ((r >> 7) * 0x11d);
    r ^= ((b >> i) & 1) * a;
  }
  return r & 0xff;
}
static void rsRemainder(const uint8_t* data, int len, int degree, uint8_t* rem) {
  uint8_t gen[32];
  memset(gen, 0, sizeof gen);
  gen[degree - 1] = 1;
  int root = 1;
  for (int i = 0; i < degree; i++) {
    for (int j = 0; j < degree; j++) {
      gen[j] = (uint8_t)gfMul(gen[j], root);
      if (j + 1 < degree) gen[j] ^= gen[j + 1];
    }
    root = gfMul(root, 2);
  }
  memset(rem, 0, degree);
  for (int k = 0; k < len; k++) {
    int f = data[k] ^ rem[0];
    memmove(rem, rem + 1, degree - 1);
    rem[degree - 1] = 0;
    for (int i = 0; i < degree; i++) rem[i] ^= (uint8_t)gfMul(gen[i], f);
  }
}

static int alnumIndex(char c) {
  const char* p = strchr(ALNUM, c);
  return (p && c) ? (int)(p - ALNUM) : -1;
}
static int qrMode(const char* t) {
  bool num = true, an = true;
  for (const char* p = t; *p; p++) {
    if (*p < '0' || *p > '9') num = false;
    if (alnumIndex(*p) < 0) an = false;
  }
  return num ? 1 : an ? 2 : 4;
}

struct Bits {
  uint8_t b[300];
  int n;
  void put(uint32_t v, int k) {
    for (int i = k - 1; i >= 0; i--) {
      if (n < (int)sizeof(b) * 8) {
        if ((v >> i) & 1) b[n >> 3] |= (uint8_t)(0x80 >> (n & 7));
        else b[n >> 3] &= (uint8_t)~(0x80 >> (n & 7));
      }
      n++;
    }
  }
};
static void qrBits(const char* t, int mode, int version, Bits& out) {
  memset(&out, 0, sizeof out);
  bool big = version >= 10;
  int len = (int)strlen(t);
  out.put(mode, 4);
  if (mode == 1) {
    out.put(len, big ? 12 : 10);
    for (int i = 0; i < len; i += 3) {
      int g = len - i < 3 ? len - i : 3, v = 0;
      for (int k = 0; k < g; k++) v = v * 10 + (t[i + k] - '0');
      out.put(v, g * 3 + 1);
    }
  } else if (mode == 2) {
    out.put(len, big ? 11 : 9);
    for (int i = 0; i < len; i += 2) {
      if (i + 1 < len) out.put(alnumIndex(t[i]) * 45 + alnumIndex(t[i + 1]), 11);
      else out.put(alnumIndex(t[i]), 6);
    }
  } else {
    out.put(len, big ? 16 : 8);
    for (int i = 0; i < len; i++) out.put((uint8_t)t[i], 8);
  }
}

static bool maskBit(int mask, int x, int y) {
  switch (mask) {
    case 0: return (x + y) % 2 == 0;
    case 1: return y % 2 == 0;
    case 2: return x % 3 == 0;
    case 3: return (x + y) % 3 == 0;
    case 4: return (x / 3 + y / 2) % 2 == 0;
    case 5: return (x * y) % 2 + (x * y) % 3 == 0;
    case 6: return ((x * y) % 2 + (x * y) % 3) % 2 == 0;
    default: return ((x + y) % 2 + (x * y) % 3) % 2 == 0;
  }
}

static int penalty(const uint8_t* mods, int size) {
  int p = 0;
  auto at = [&](int x, int y) { return (int)mods[y * size + x]; };
  for (int pass = 0; pass < 2; pass++) {
    for (int a = 0; a < size; a++) {
      int run = 1;
      for (int b = 1; b <= size; b++) {
        bool same = b < size && (pass ? at(a, b) == at(a, b - 1) : at(b, a) == at(b - 1, a));
        if (same) run++;
        else { if (run >= 5) p += run - 2; run = 1; }
      }
      for (int b = 0; b + 11 <= size; b++) {
        int s = 0;
        for (int k = 0; k < 11; k++) s = (s << 1) | (pass ? at(a, b + k) : at(b + k, a));
        if (s == 0x5d0 || s == 0x05d) p += 40;
      }
    }
  }
  for (int y = 0; y + 1 < size; y++)
    for (int x = 0; x + 1 < size; x++) {
      int c = at(x, y);
      if (c == at(x + 1, y) && c == at(x, y + 1) && c == at(x + 1, y + 1)) p += 3;
    }
  int dark = 0;
  for (int i = 0; i < size * size; i++) dark += mods[i];
  int dev = dark * 20 - size * size * 10;
  if (dev < 0) dev = -dev;
  p += 10 * (dev / (size * size));
  return p;
}

static uint8_t fnMap[QR_MAX_SIZE * QR_MAX_SIZE];
static uint8_t baseMods[QR_MAX_SIZE * QR_MAX_SIZE];

bool qrEncode(const char* text, Qr& out) {
  int len = (int)strlen(text);
  if (len == 0 || len > QR_MAX_TEXT) return false;
  for (int i = 0; i < len; i++)
    if ((unsigned char)text[i] < 32 || (unsigned char)text[i] > 126) return false;
  int mode = qrMode(text);
  int version = 0;
  char ecc = 0;
  static Bits bits;
  const char eccs[2] = {'M', 'L'};
  for (int e = 0; e < 2 && !version; e++)
    for (int v = 1; v <= QR_MAX_VERSION && !version; v++) {
      const EcRow& r = eccs[e] == 'M' ? QR_M[v] : QR_L[v];
      int cap = (r.b1 * r.d1 + r.b2 * r.d2) * 8;
      qrBits(text, mode, v, bits);
      if (bits.n <= cap) { version = v; ecc = eccs[e]; }
    }
  if (!version) return false;
  const EcRow& r = ecc == 'M' ? QR_M[version] : QR_L[version];
  int dataLen = r.b1 * r.d1 + r.b2 * r.d2;
  qrBits(text, mode, version, bits);
  for (int i = 0; i < 4 && bits.n < dataLen * 8; i++) bits.put(0, 1);
  while (bits.n % 8) bits.put(0, 1);
  static uint8_t data[300], words[400];
  int dn = bits.n / 8;
  memcpy(data, bits.b, dn);
  for (int pad = 0xec; dn < dataLen; pad ^= 0xec ^ 0x11) data[dn++] = (uint8_t)pad;
  // blocks, error correction, interleave
  static uint8_t ecs[8][32];
  int starts[8], lens[8], nb = r.b1 + r.b2, k = 0;
  for (int i = 0; i < nb; i++) {
    lens[i] = i < r.b1 ? r.d1 : r.d2;
    starts[i] = k;
    rsRemainder(data + k, lens[i], r.ec, ecs[i]);
    k += lens[i];
  }
  int wn = 0, maxd = r.d1 > r.d2 ? r.d1 : r.d2;
  for (int i = 0; i < maxd; i++)
    for (int b = 0; b < nb; b++)
      if (i < lens[b]) words[wn++] = data[starts[b] + i];
  for (int i = 0; i < r.ec; i++)
    for (int b = 0; b < nb; b++) words[wn++] = ecs[b][i];

  int size = 17 + 4 * version;
  uint8_t* mods = out.mods;
  memset(mods, 0, sizeof out.mods);
  memset(fnMap, 0, sizeof fnMap);
  auto set = [&](int x, int y, int dark) { mods[y * size + x] = dark ? 1 : 0; fnMap[y * size + x] = 1; };
  for (int i = 0; i < size; i++) { set(6, i, i % 2 == 0); set(i, 6, i % 2 == 0); }
  const int centers[3][2] = {{3, 3}, {size - 4, 3}, {3, size - 4}};
  for (auto& c : centers)
    for (int dy = -4; dy <= 4; dy++)
      for (int dx = -4; dx <= 4; dx++) {
        int x = c[0] + dx, y = c[1] + dy, adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy, dist = adx > ady ? adx : ady;
        if (x >= 0 && y >= 0 && x < size && y < size) set(x, y, dist != 2 && dist != 4);
      }
  int na = QR_ALIGN_N[version];
  for (int i = 0; i < na; i++)
    for (int j = 0; j < na; j++) {
      if ((i == 0 && j == 0) || (i == 0 && j == na - 1) || (i == na - 1 && j == 0)) continue;
      for (int dy = -2; dy <= 2; dy++)
        for (int dx = -2; dx <= 2; dx++) {
          int adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy;
          set(QR_ALIGN[version][i] + dx, QR_ALIGN[version][j] + dy, (adx > ady ? adx : ady) != 1);
        }
    }
  int eccBits = ecc == 'L' ? 1 : 0;
  auto drawFormat = [&](int mask) {
    int v = (eccBits << 3) | mask, rr = v;
    for (int i = 0; i < 10; i++) rr = (rr << 1) ^ ((rr >> 9) * 0x537);
    int b = ((v << 10) | rr) ^ 0x5412;
    auto bit = [&](int i) { return (b >> i) & 1; };
    for (int i = 0; i <= 5; i++) set(8, i, bit(i));
    set(8, 7, bit(6));
    set(8, 8, bit(7));
    set(7, 8, bit(8));
    for (int i = 9; i < 15; i++) set(14 - i, 8, bit(i));
    for (int i = 0; i < 8; i++) set(size - 1 - i, 8, bit(i));
    for (int i = 8; i < 15; i++) set(8, size - 15 + i, bit(i));
    set(8, size - 8, 1);
  };
  drawFormat(0);
  if (version >= 7) {
    int rr = version;
    for (int i = 0; i < 12; i++) rr = (rr << 1) ^ ((rr >> 11) * 0x1f25);
    int b = (version << 12) | rr;
    for (int i = 0; i < 18; i++) {
      int bit = (b >> i) & 1, a = size - 11 + (i % 3), c = i / 3;
      set(a, c, bit);
      set(c, a, bit);
    }
  }
  int bi = 0;
  for (int right = size - 1; right >= 1; right -= 2) {
    if (right == 6) right = 5;
    for (int vert = 0; vert < size; vert++)
      for (int j = 0; j < 2; j++) {
        int x = right - j;
        bool upward = ((right + 1) & 2) == 0;
        int y = upward ? size - 1 - vert : vert;
        if (!fnMap[y * size + x] && bi < wn * 8) {
          mods[y * size + x] = (words[bi >> 3] >> (7 - (bi & 7))) & 1;
          bi++;
        }
      }
  }
  memcpy(baseMods, mods, size * size);
  int best = -1, bestP = INT_MAX;
  for (int mask = 0; mask < 8; mask++) {
    memcpy(mods, baseMods, size * size);
    for (int y = 0; y < size; y++)
      for (int x = 0; x < size; x++)
        if (!fnMap[y * size + x] && maskBit(mask, x, y)) mods[y * size + x] ^= 1;
    drawFormat(mask);
    int p = penalty(mods, size);
    if (p < bestP) { bestP = p; best = mask; }
  }
  memcpy(mods, baseMods, size * size);
  for (int y = 0; y < size; y++)
    for (int x = 0; x < size; x++)
      if (!fnMap[y * size + x] && maskBit(best, x, y)) mods[y * size + x] ^= 1;
  drawFormat(best);
  out.size = (uint8_t)size;
  out.version = (uint8_t)version;
  out.ecc = ecc;
  out.mask = (uint8_t)best;
  return true;
}

// encodeURIComponent for ASCII
static void uriEncode(const char* s, char* out, size_t n) {
  static const char* keep = "-_.!~*'()";
  size_t k = 0;
  for (; *s && k + 4 < n; s++) {
    unsigned char c = (unsigned char)*s;
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || strchr(keep, c)) out[k++] = (char)c;
    else k += snprintf(out + k, n - k, "%%%02X", c);
  }
  out[k] = 0;
}
void waLink(const char* number, const char* text, char* out, size_t n) {
  char digits[24];
  size_t k = 0;
  for (const char* p = number; *p && k + 1 < sizeof digits; p++)
    if (*p >= '0' && *p <= '9') digits[k++] = *p;
  digits[k] = 0;
  if (!k) { out[0] = 0; return; }
  const char* d = digits;
  char full[28];
  if (digits[0] == '0') { snprintf(full, sizeof full, "62%s", digits + 1); d = full; }
  if (text && *text) {
    char enc[200];
    uriEncode(text, enc, sizeof enc);
    snprintf(out, n, "https://wa.me/%s?text=%s", d, enc);
  } else {
    snprintf(out, n, "https://wa.me/%s", d);
  }
}
void lostQrText(const State& T, char* out, size_t n) {
  if (T.wa[0]) {
    char msg[96];
    if (T.name[0]) snprintf(msg, sizeof msg, "Halo %s, saya menemukan KIN milikmu.", T.name);
    else snprintf(msg, sizeof msg, "Halo, saya menemukan KIN milikmu.");
    waLink(T.wa, msg, out, n);
  } else if (T.ig[0]) {
    snprintf(out, n, "https://instagram.com/%s", T.ig[0] == '@' ? T.ig + 1 : T.ig);
  } else {
    out[0] = 0;
  }
}

void cardQrText(const State& T, char* out, size_t n) {
  if (T.qrCard[0]) snprintf(out, n, "%s", T.qrCard);
  else if (T.wa[0]) waLink(T.wa, nullptr, out, n);
  else if (T.ig[0]) snprintf(out, n, "https://instagram.com/%s", T.ig[0] == '@' ? T.ig + 1 : T.ig);
  else out[0] = 0;
}

// ---------- state helpers ----------
static void addRow(State& T, uint8_t type) {
  if (T.nrows >= MAX_ROWS) { memmove(T.rows, T.rows + 1, MAX_ROWS - 1); T.nrows = MAX_ROWS - 1; }
  T.rows[T.nrows++] = type;
  T.counts[type]++;
}

// ---------- reading ----------
static void rollLog(State& T, int32_t D) {
  if (T.logDay < 0) { T.logDay = D; return; }
  int32_t shift = D - T.logDay;
  if (shift <= 0) return;
  for (int i = LOG_DAYS - 1; i >= 0; i--) T.log[i] = i - shift >= 0 ? T.log[i - shift] : 0;
  T.logDay = D;
}
bool addBook(State& T, const char* title, int total) {
  if (T.nbooks >= MAX_BOOKS || !title || !*title || total < 1) return false;
  Book& b = T.books[T.nbooks];
  copyAscii(b.title, sizeof b.title, title);
  if (!b.title[0]) return false;
  b.total = (uint16_t)(total > 9999 ? 9999 : total);
  b.page = 0;
  b.start = -1;
  b.done = -1;
  T.nbooks++;
  return true;
}
int readPages(State& T, int32_t D, int i, int n) {
  if (i < 0 || i >= T.nbooks) return -1;
  Book& b = T.books[i];
  if (b.done >= 0) return -1;
  rollLog(T, D);
  int before = b.page;
  int page = b.page + n;
  b.page = (uint16_t)(page > b.total ? b.total : page);
  if (b.start < 0) b.start = D;
  int sum = T.log[0] + (b.page - before);
  T.log[0] = (uint16_t)(sum > 9999 ? 9999 : sum);
  if (b.page - before > 0 && (T.nrows == 0 || T.rows[T.nrows - 1] != ROW_BACA)) addRow(T, ROW_BACA);
  if (b.page >= b.total) { b.done = D; T.finished++; return 1; }
  return 0;
}
bool readingToday(const State& T, int32_t D) { return T.logDay == D && T.log[0] > 0; }
void logWindow(const State& T, int32_t D, uint16_t out[LOG_DAYS]) {
  int32_t lag = T.logDay < 0 ? LOG_DAYS : D - T.logDay;
  int o = 0;
  for (int k = LOG_DAYS - 1; k >= 0; k--) {
    int32_t i = k - lag;
    out[o++] = (i >= 0 && i < LOG_DAYS) ? T.log[i] : 0;
  }
}
int streak(const State& T, int32_t D) {
  uint16_t w[LOG_DAYS];
  logWindow(T, D, w);
  int k = LOG_DAYS - 1, s = 0;
  if (w[k] == 0) k--;
  while (k >= 0 && w[k] > 0) { s++; k--; }
  return s;
}
int pace(const State& T, int32_t D) {
  uint16_t w[LOG_DAYS];
  logWindow(T, D, w);
  int pages = 0, days = 0;
  for (int k = LOG_DAYS - 7; k < LOG_DAYS; k++)
    if (w[k] > 0) { pages += w[k]; days++; }
  return days ? (pages + days - 1) / days : 0;
}
const Book* currentBook(const State& T) {
  for (int i = 0; i < T.nbooks; i++)
    if (T.books[i].done < 0 && T.books[i].page > 0) return &T.books[i];
  for (int i = 0; i < T.nbooks; i++)
    if (T.books[i].done < 0) return &T.books[i];
  return nullptr;
}

// ---------- Lingkar ----------
const char* const SAPA_WEAK[6] = {
    "Sapa satu orang yang biasanya cuma kamu lewati: satpam, penjual, tetangga.",
    "Tanyakan nama penjual langgananmu, lalu ingat namanya.",
    "Ucapkan terima kasih sambil menatap mata ke kasir atau pengemudi ojol.",
    "Puji satu hal kecil dari orang yang kamu temui hari ini.",
    "Ngobrol dua menit dengan orang di sebelahmu saat menunggu.",
    "Bantu satu orang tanpa diminta: tahan pintu, angkat barang.",
};
const char* const SAPA_FRIEND[8] = {
    "Kirim pesan pendek ke %s. Tanyakan satu hal kecil tentang harinya.",
    "Ceritakan ke %s satu kenangan kalian yang tiba-tiba kamu ingat.",
    "Kirim foto sesuatu yang mengingatkanmu pada %s.",
    "Ajak %s minum kopi atau jalan sore minggu ini.",
    "Ucapkan terima kasih ke %s untuk satu hal yang spesifik.",
    "Telepon %s lima menit saja. Suara lebih hangat daripada teks.",
    "Tanya %s: sedang semangat mengerjakan apa?",
    "Kirim lagu yang sedang kamu suka ke %s.",
};
const char* const MAKNA_Q[7] = {
    "Hari ini, apa yang kamu berikan untuk orang lain, sekecil apa pun?",
    "Apa yang hari ini membuatmu merasa hidup?",
    "Hal sulit apa yang hari ini kamu hadapi dengan baik?",
    "Siapa yang hari ini membuat harimu lebih ringan?",
    "Apa yang hari ini kamu kerjakan dengan sepenuh hati?",
    "Kalau hari ini diulang, bagian mana yang ingin kamu simpan?",
    "Apa yang kamu pelajari tentang dirimu hari ini?",
};
const char* const MAKNA_A[3] = {"Aku memberi sesuatu", "Aku menikmati sesuatu", "Aku bertahan dengan baik"};
const char* const MAKNA_SAY[3] = {
    "Kebaikan kecil itu kusimpan di saku syal. Ia hangat.",
    "Kubuka jendela sedikit supaya rasa senangnya tidak keluar semua.",
    "Kamu kuat hari ini. Besok boleh pelan-pelan.",
};
const char* const KAGUM[5] = {
    "Saat jalan nanti, cari satu hal yang membuatmu kagum: langit, pohon tua, cahaya sore.",
    "Lihat ke atas selama satu menit. Hitung warna yang ada di langit.",
    "Temukan satu detail kecil yang belum pernah kamu perhatikan di jalan yang biasa.",
    "Dengarkan suara paling jauh yang bisa kamu tangkap.",
    "Perhatikan bayanganmu sendiri sore ini. Panjang sekali, kan?",
};
const char* const SAPA_SAY[3] = {"Satu benang baru untuk syalku. Terima kasih.", "Aku bisa merasakan hangatnya dari sini.",
                                 "Dunia jadi sedikit lebih kecil, dengan cara yang baik."};

int sapaPick(const State& T, int32_t D, uint32_t seed, char* out, size_t n) {
  int np = T.npeople;
  if (!np) {
    snprintf(out, n, "%s", SAPA_WEAK[kin::mix2(seed, (uint32_t)D, 0x5a) % 6]);
    return -1;
  }
  // order by last greeting (never first), then by index
  int order[MAX_PEOPLE];
  for (int i = 0; i < np; i++) order[i] = i;
  for (int i = 1; i < np; i++) {
    int x = order[i], j = i - 1;
    while (j >= 0 && T.people[order[j]].last > T.people[x].last) { order[j + 1] = order[j]; j--; }
    order[j + 1] = x;
  }
  int who = order[T.sapaSkip % np];
  const char* tpl = SAPA_FRIEND[kin::mix3(seed, (uint32_t)D, (uint32_t)who, 0x5b) % 8];
  const char* at = strstr(tpl, "%s");
  snprintf(out, n, "%.*s%s%s", (int)(at - tpl), tpl, T.people[who].name, at + 2);
  return who;
}
bool sapaDone(State& T, int32_t D, int who) {
  if (T.sapaDay == D) return false;
  if (who >= 0 && who < T.npeople) { T.people[who].last = D; T.people[who].n++; }
  T.sapaDay = D;
  T.sapaSkip = 0;
  addRow(T, ROW_SAPA);
  return true;
}
int daysSince(const Person& p, int32_t D) { return p.last < 0 ? -1 : (int)(D - p.last); }
const char* maknaQuestion(int32_t D, uint32_t seed) { return MAKNA_Q[kin::mix2(seed, (uint32_t)D, 0x6d) % 7]; }
bool maknaAnswer(State& T, int32_t D, int a) {
  if (T.maknaDay == D || a < 0 || a > 2) return false;
  T.maknaDay = D;
  T.makna[a]++;
  addRow(T, ROW_MAKNA);
  return true;
}
const char* kagumText(int32_t D, uint32_t seed) { return KAGUM[kin::mix2(seed, (uint32_t)D, 0x6b) % 5]; }

bool addFriend(State& T, const char* name, const char* handle, const char* reading, int32_t D) {
  Friend f;
  memset(&f, 0, sizeof f);
  copyAscii(f.name, sizeof f.name, name);
  copyAscii(f.handle, sizeof f.handle, handle);
  copyAscii(f.reading, sizeof f.reading, reading);
  f.day = D;
  int found = -1;
  for (int i = 0; i < T.nfriends; i++)
    if (!strcmp(T.friends[i].name, f.name) && !strcmp(T.friends[i].handle, f.handle)) { found = i; break; }
  if (found >= 0) {
    memmove(&T.friends[found], &T.friends[found + 1], (T.nfriends - found - 1) * sizeof(Friend));
    T.nfriends--;
  } else {
    addRow(T, ROW_TEMU);
  }
  int keep = T.nfriends < MAX_FRIENDS ? T.nfriends : MAX_FRIENDS - 1;
  memmove(&T.friends[1], &T.friends[0], keep * sizeof(Friend));
  T.friends[0] = f;
  T.nfriends = (uint8_t)(keep + 1);
  return found < 0;
}

// ---------- important dates ----------
bool nextDate(const State& T, int32_t D, const char** label, int* days) {
  bool any = false;
  for (int i = 0; i < T.ndates; i++) {
    const DateMark& d = T.dates[i];
    int32_t target = d.day;
    if (d.yearly) {
      int y, m, dd, yy, mm, ddd;
      kin::dateOf(d.day, &y, &m, &dd);
      kin::dateOf(D, &yy, &mm, &ddd);
      target = (int32_t)(kin::minutesFrom(yy, m, dd, 0, 0) / 1440);
      if (target < D) target = (int32_t)(kin::minutesFrom(yy + 1, m, dd, 0, 0) / 1440);
    }
    if (target >= D && (!any || target - D < *days)) { *label = d.label; *days = (int)(target - D); any = true; }
  }
  return any;
}

// ---------- lost mode ----------
bool hasContact(const State& T) { return T.wa[0] || T.ig[0]; }
bool checkLost(State& T, uint32_t now) {
  if (T.lost || !hasContact(T) || !T.lostHours || !T.lastPress) return false;
  if (now - T.lastPress >= (uint32_t)T.lostHours * 60) {
    T.lost = 1;
    T.lostSince = now;
    T.entered[0] = 0;
    T.ntrail = 0;
    return true;
  }
  return false;
}
void setLost(State& T, uint32_t now, bool on) {
  T.lost = on;
  T.entered[0] = 0;
  if (on) { T.lostSince = now; T.ntrail = 0; }
}
int lostPress(State& T, char btn) {
  size_t n = strlen(T.entered);
  if (n + 1 < sizeof T.entered) { T.entered[n] = btn; T.entered[n + 1] = 0; }
  if (strlen(T.entered) < strlen(T.key)) return 0;
  bool ok = !strcmp(T.entered, T.key);
  T.entered[0] = 0;
  if (ok) { T.lost = 0; return 1; }
  return -1;
}
void lostMoved(State& T, uint32_t now) {
  if (!T.lost) return;
  if (T.ntrail && now - T.trail[T.ntrail - 1] < 30) return;
  if (T.ntrail >= MAX_TRAIL) { memmove(T.trail, T.trail + 1, (MAX_TRAIL - 1) * sizeof(uint32_t)); T.ntrail = MAX_TRAIL - 1; }
  T.trail[T.ntrail++] = now;
}

}  // namespace tools
