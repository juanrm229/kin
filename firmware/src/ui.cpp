#include "ui.h"

#include <GxEPD2_BW.h>
#include <SPI.h>

#include "art.h"
#include "config.h"
#include "hal.h"
#include "soullink.h"
#include "storage.h"
#include "toolstore.h"

using namespace kin;

namespace ui {

static GxEPD2_BW<GxEPD2_154_D67, GxEPD2_154_D67::HEIGHT> display(
    GxEPD2_154_D67(PIN_EPD_CS, PIN_EPD_DC, PIN_EPD_RST, PIN_EPD_BUSY));

static const int W_PX = 200, H_PX = 200, CHARS = 32, LINE_H = 10, ROW_H = 14;
static uint8_t partialCount = 0;

// ---------- views ----------
// lists first, then text views, then custom screens (web/sim.js uses the same order and layout)
enum ViewId : uint8_t {
  L_TEMANI, L_ARSIP, L_TANYA, L_DIARY, L_MUSEUM, L_LETTERS, L_SAKU, L_BUKU, L_LINGKAR, L_FRIENDS,
  T_NOTE, T_ENTRY, T_CAPSULE, T_SAPA, T_MAKNA, T_LOSTINFO,
  V_CARD, V_QRIS, V_TIME, V_BOOK, V_READSTATS, V_SCARF
};
static bool isList(uint8_t id) { return id <= L_FRIENDS; }
static bool isCustom(uint8_t id) { return id >= V_CARD; }
struct View { uint8_t id, sel, scroll; int8_t param; };
static View stack[6];
static int depth = 0;  // 0 = home
static char noteTitle[40];
static char noteBody[420];
static char lostMsg[24];

static int lettersIdx[DIARY], nLetters = 0;
static int museumIdx[NOBJ], nMuseum = 0;

static const char* const FACE_NAMES[4] = {"Kamar", "Kartu", "QRIS", "Waktu"};
static const char* const SAKU[6] = {"Kartu nama", "QRIS", "Waktu & sholat", "Buku", "Lingkar", "Mode hilang"};
static const char* const LINGKAR[5] = {"Sapa hari ini", "Makna malam ini", "Jalan kagum", "Syal KIN", "Temu: tukar kartu"};
static const char* const BOOK_ACTS[3] = {"+1 halaman", "+10 halaman", "Tandai selesai"};
static const char* const SAPA_ACTS[2] = {"Sudah kulakukan", "Ganti orang"};
static const char* const LOST_ACTS[1] = {"Pasang tanda sekarang"};
static const char* const KIN_SPRITE[15] = {
    "......##......", ".....#oo#.....", "......##......", "......#.......", "...########...",
    "..#oooooooo#..", ".#oooooooooo#.", ".#ooXXooXXoo#.", ".#ooXXooXXoo#.", ".#oooooooooo#.",
    ".#ooooXXoooo#.", "..#oooooooo#..", "...########...", "...#o#..#o#...", "...##....##..."};

static tools::State& T() { return toolstore::get(); }
static int32_t today() { return (int32_t)dayOf(kinNowMinutes()); }

void begin(bool coldBoot) {
  SPI.begin(PIN_EPD_SCK, -1, PIN_EPD_MOSI, PIN_EPD_CS);
  display.init(0, coldBoot, 2, false, SPI, SPISettings(4000000, MSBFIRST, SPI_MODE0));
  display.setRotation(0);
  display.setTextColor(GxEPD_BLACK);
  display.setTextWrap(false);
  display.setFont(nullptr);  // built-in 6x8 font
  display.setTextSize(1);
}

void hibernate() { display.hibernate(); }

// ---------- drawing helpers ----------
static void text(int x, int y, const char* s, bool inverse = false, int size = 1) {
  display.setTextSize(size);
  display.setTextColor(inverse ? GxEPD_WHITE : GxEPD_BLACK);
  display.setCursor(x, y);
  display.print(s);
  display.setTextSize(1);
}
// at most n characters of s
static void textN(int x, int y, const char* s, int n, bool inverse = false, int size = 1) {
  char b[CHARS + 1];
  snprintf(b, sizeof b, "%.*s", n < CHARS ? n : CHARS, s);
  text(x, y, b, inverse, size);
}
static void textCenter(int cx, int y, const char* s, int size = 1) { text(cx - (int)strlen(s) * 3 * size, y, s, false, size); }
static void textRight(int rx, int y, const char* s) { text(rx - (int)strlen(s) * 6, y, s); }
static void hline(int y) { display.drawFastHLine(0, y, W_PX, GxEPD_BLACK); }
static void header(const char* title) { textN(4, 6, title, 32); hline(17); }

// word wrap into fixed lines, returns number of lines
static int wrap(const char* s, char lines[][CHARS + 1], int maxLines, int chars = CHARS) {
  int n = 0, len = 0;
  char cur[CHARS + 1] = "";
  const char* p = s;
  while (*p && n < maxLines) {
    if (*p == '\n') { strcpy(lines[n++], cur); cur[0] = 0; len = 0; p++; continue; }
    const char* w = p;
    while (*p && *p != ' ' && *p != '\n') p++;
    int wl = (int)(p - w);
    if (wl > chars) wl = chars;
    if (len && len + 1 + wl > chars) { strcpy(lines[n++], cur); cur[0] = 0; len = 0; if (n >= maxLines) break; }
    if (len) cur[len++] = ' ';
    memcpy(cur + len, w, wl);
    len += wl;
    cur[len] = 0;
    while (*p == ' ') p++;
  }
  if (len && n < maxLines) strcpy(lines[n++], cur);
  return n;
}
static void paragraph(int x, int y, const char* s, int maxLines, int chars = CHARS) {
  static char lines[16][CHARS + 1];
  int n = wrap(s, lines, maxLines < 16 ? maxLines : 16, chars);
  for (int i = 0; i < n; i++) text(x, y + i * LINE_H, lines[i]);
}

static void topBar(const World& W, uint16_t mv) {
  char buf[24];
  snprintf(buf, sizeof buf, "KIN %s", NAMES[W.name]);
  text(3, 4, buf);
  uint32_t m = W.t % 1440;
  snprintf(buf, sizeof buf, "%02lu.%02lu", (unsigned long)(m / 60), (unsigned long)(m % 60));
  textCenter(122, 4, buf);
  // battery icon
  int pct = mv ? hal::batteryPercent(mv) : 0;
  display.drawRect(176, 3, 19, 9, GxEPD_BLACK);
  display.fillRect(195, 5, 2, 5, GxEPD_BLACK);
  display.fillRect(178, 5, (15 * pct) / 100, 5, GxEPD_BLACK);
  hline(15);
}

static void bottomBar(const char* a, const char* b, const char* c) {
  hline(181);
  textCenter(33, 188, a);
  textCenter(100, 188, b);
  textCenter(167, 188, c);
}

static void meter(int x, int y, const char* label, int v) {
  text(x, y, label);
  int lx = x + (int)strlen(label) * 6 + 4;
  for (int i = 0; i < 5; i++) {
    if (i < v) display.fillRect(lx + i * 9, y - 1, 7, 9, GxEPD_BLACK);
    else display.drawRect(lx + i * 9, y - 1, 7, 9, GxEPD_BLACK);
  }
}

// KIN at any place and size, outside the room (body light, outline and face dark)
static void spriteAt(int x, int y, int s) {
  for (int r = 0; r < 15; r++)
    for (int c = 0; c < 14; c++) {
      char ch = KIN_SPRITE[r][c];
      if (ch == '.') continue;
      display.fillRect(x + c * s, y + r * s, s, s, ch == 'o' ? GxEPD_WHITE : GxEPD_BLACK);
    }
}

// one QR code is kept encoded; switching screens re-encodes (a few ms)
static const tools::Qr* qr(const char* s) {
  static tools::Qr q;
  static char src[tools::QR_MAX_TEXT + 1] = "";
  static bool ok = false;
  if (!s || !*s) return nullptr;
  if (strcmp(s, src) != 0 || !src[0]) {
    snprintf(src, sizeof src, "%s", s);
    ok = tools::qrEncode(src, q);
  }
  return ok ? &q : nullptr;
}
static void drawQr(const tools::Qr& q, int x, int y, int s) {
  for (int j = 0; j < q.size; j++)
    for (int i = 0; i < q.size; i++)
      if (q.mods[j * q.size + i]) display.fillRect(x + i * s, y + j * s, s, s, GxEPD_BLACK);
}
static void bars(const uint16_t* vals, int n, int x, int y, int h, int w, int gap) {  // bottom at y + h
  int max = 1;
  for (int k = 0; k < n; k++) if (vals[k] > max) max = vals[k];
  for (int k = 0; k < n; k++) {
    int v = vals[k], bh = v ? (v * h + max - 1) / max : 0;
    if (v && bh < 1) bh = 1;
    if (bh) display.fillRect(x + k * (w + gap), y + h - bh, w, bh, GxEPD_BLACK);
    display.fillRect(x + k * (w + gap), y + h, w, 1, GxEPD_BLACK);
  }
}

static void startFrame(bool full) {
  if (full || partialCount >= FULL_REFRESH_EVERY) { display.setFullWindow(); partialCount = 0; }
  else { display.setPartialWindow(0, 0, W_PX, H_PX); partialCount++; }
  display.firstPage();
}

// ---------- home ----------
static void paintHome(const World& W, uint16_t mv) {
  display.fillScreen(GxEPD_WHITE);
  topBar(W, mv);
  art::drawScene(display, W, GxEPD_BLACK, GxEPD_WHITE, T().finished);
  int act = activity(W);
  char buf[40];
  if (hal::usbPowered()) snprintf(buf, sizeof buf, "baterai sedang diisi");
  else if (mv && mv < BAT_LOW_MV) snprintf(buf, sizeof buf, "mengantuk... isi daya, ya");
  else snprintf(buf, sizeof buf, "%s", ACTIVITY[act]);
  text(4, 147, buf);
  meter(4, 163, "teh", W.warmth);
  meter(104, 163, "rehat", W.rest);
  if (firstUnanswered(W) >= 0) text(178, 147, "[*]");
  else if (T().sapaDay != today()) text(178, 147, "(+)");
  bottomBar("TEMANI", "ARSIP", "SAKU");
}

// ---------- Saku screens ----------
static void faceBar(bool isFace, uint8_t mine, const char* s) {
  if (isFace) { hline(181); char b[CHARS + 1]; snprintf(b, sizeof b, "%s", s); textCenter(100, 188, b); }
  else bottomBar("", T().face == mine ? "LEPAS" : "PASANG", "KEMBALI");
}
static const char* cardQrText() {
  static char buf[tools::QR_MAX_TEXT + 1];
  tools::cardQrText(T(), buf, sizeof buf);
  return buf;
}
static void paintCard(const World& W, bool isFace) {
  display.fillScreen(GxEPD_WHITE);
  const tools::State& t = T();
  const char* link = cardQrText();
  if (!t.name[0] && !link[0]) {
    header("Kartu nama");
    paragraph(4, 26, "Kartu namamu masih kosong. Isi nama, kontak, dan link lewat Meja KIN, lalu kirim ke KIN.", 12);
    faceBar(isFace, tools::FACE_CARD, "kartu nama");
    return;
  }
  textN(8, 8, t.name, 15, false, 2);
  textN(8, 30, t.tag, 31);
  display.fillRect(8, 42, 184, 1, GxEPD_BLACK);
  int rx = 8;
  if (const tools::Qr* q = qr(link)) {
    int s = 124 / q->size;
    s = s < 1 ? 1 : s > 3 ? 3 : s;
    drawQr(*q, 8, 50, s);
    rx = 8 + q->size * s + 10;
  }
  int cw = (196 - rx) / 6, y = 54;
  if (t.wa[0]) { text(rx, y, "WA"); textN(rx, y + 10, t.wa, cw); y += 26; }
  if (t.ig[0]) { text(rx, y, "IG"); textN(rx, y + 10, t.ig, cw); y += 26; }
  spriteAt(196 - 28, 146, 2);
  char b[48];
  snprintf(b, sizeof b, "KIN %s menjaga kartu ini", NAMES[W.name]);
  faceBar(isFace, tools::FACE_CARD, b);
}
static void paintQris(bool isFace) {
  display.fillScreen(GxEPD_WHITE);
  const tools::State& t = T();
  const tools::Qr* q = qr(t.qrQris);
  if (!q) {
    header("QRIS");
    paragraph(4, 26, "QRIS belum diisi. Di Meja KIN, unggah gambar QRIS-mu atau tempel isinya, lalu kirim ke KIN.", 12);
    faceBar(isFace, tools::FACE_QRIS, "QRIS");
    return;
  }
  int s = 178 / q->size;
  s = s < 1 ? 1 : s > 4 ? 4 : s;
  int w = q->size * s;
  drawQr(*q, 100 - w / 2, 92 - w / 2, s);
  char a[40], cap[48];
  if (t.name[0]) snprintf(a, sizeof a, "QRIS %s", t.name);
  else snprintf(a, sizeof a, "QRIS");
  a[18] = 0;
  snprintf(cap, sizeof cap, "%s%s", a, isFace ? "" : (t.face == tools::FACE_QRIS ? "  B:lepas" : "  B:pasang"));
  cap[32] = 0;
  textCenter(100, 190, cap);
}
static void paintTime(bool isFace) {
  display.fillScreen(GxEPD_WHITE);
  const tools::State& t = T();
  uint32_t now = kinNowMinutes();
  int32_t d = (int32_t)dayOf(now);
  int m = (int)(now % 1440), times[7];
  tools::prayerTimes(d, t.lat, t.lon, t.tz, times);
  char b[64], hm[8];
  tools::dateText(d, b, sizeof b);
  textN(4, 3, b, 32);
  tools::hijriText(d, t.hijriAdj, b, sizeof b);
  textN(4, 13, b, 24);
  snprintf(b, sizeof b, "%.8s", t.city);
  textRight(196, 13, b);
  hline(23);
  int left, nx = tools::nextPrayer(times, m, &left);
  for (int i = 0; i < 7; i++) {
    int y = 28 + i * 13;
    bool sel = i == nx;
    if (sel) display.fillRect(0, y - 2, W_PX, 12, GxEPD_BLACK);
    text(10, y, tools::PRAYER_NAMES[i], sel);
    tools::hhmm(times[i], hm, sizeof hm);
    text(150, y, hm, sel);
  }
  hline(120);
  snprintf(b, sizeof b, "%s %d j %d m lagi", tools::PRAYER_NAMES[nx], left / 60, left % 60);
  textN(4, 125, b, 32);
  const char* label;
  int days;
  if (tools::nextDate(t, d, &label, &days)) {
    if (days) snprintf(b, sizeof b, "%s: %d hari lagi", label, days);
    else snprintf(b, sizeof b, "Hari ini: %s!", label);
    textN(4, 137, b, 32);
  }
  int hy, hmo, hd;
  tools::hijri(d, t.hijriAdj, &hy, &hmo, &hd);
  if (hmo == 9) {
    tools::hhmm(times[5], hm, sizeof hm);
    snprintf(b, sizeof b, "Ramadan hari ke-%d. Buka %s", hd, hm);
    textN(4, 149, b, 32);
  }
  if (t.tz >= 7 && t.tz <= 9) snprintf(b, sizeof b, "zona %s", t.tz == 7 ? "WIB" : t.tz == 8 ? "WITA" : "WIT");
  else snprintf(b, sizeof b, "zona UTC+%d", t.tz);
  text(4, 161, b);
  tools::hhmm(m, hm, sizeof hm);
  snprintf(b, sizeof b, "diperbarui %s", hm);
  faceBar(isFace, tools::FACE_TIME, b);
}
static void paintBook(const World& W, const View& v) {
  display.fillScreen(GxEPD_WHITE);
  const tools::State& t = T();
  const tools::Book& b = t.books[v.param];
  int32_t d = today();
  header(b.done >= 0 ? "Buku - selesai" : "Buku");
  paragraph(4, 22, b.title, 2);
  int p = tools::pace(t, d), left = b.total - b.page, eta = p && left ? (left + p - 1) / p : 0, pc = b.page * 100 / b.total;
  display.drawRect(4, 44, 192, 12, GxEPD_BLACK);
  display.fillRect(6, 46, 188 * b.page / b.total, 8, GxEPD_BLACK);
  char s[48];
  snprintf(s, sizeof s, "hal %u / %u", b.page, b.total);
  text(4, 61, s);
  snprintf(s, sizeof s, "%d%%", pc);
  textRight(196, 61, s);
  if (b.done >= 0) snprintf(s, sizeof s, "selesai hari ke-%lu", (unsigned long)relDay(W, (uint32_t)b.done * 1440u));
  else if (p) snprintf(s, sizeof s, "%d hal/hari, +-%d hari lagi", p, eta);
  else snprintf(s, sizeof s, "belum ada catatan baca");
  textN(4, 73, s, 32);
  snprintf(s, sizeof s, "beruntun %d hari", tools::streak(t, d));
  text(4, 85, s);
  uint16_t w[tools::LOG_DAYS];
  tools::logWindow(t, d, w);
  bars(w, tools::LOG_DAYS, 4, 98, 22, 11, 2);
  int na = b.done >= 0 ? 0 : 3, top = 178 - na * ROW_H;
  for (int i = 0; i < na; i++) {
    int y = top + i * ROW_H;
    if (i == v.sel) { display.fillRect(0, y, W_PX, ROW_H - 1, GxEPD_BLACK); text(6, y + 3, BOOK_ACTS[i], true); }
    else { hline(y); text(6, y + 3, BOOK_ACTS[i]); }
  }
  bottomBar(na ? "TURUN" : "", na ? "PILIH" : "OKE", "KEMBALI");
}
static void paintReadStats() {
  display.fillScreen(GxEPD_WHITE);
  const tools::State& t = T();
  int32_t d = today();
  header("Statistik baca");
  uint16_t w[tools::LOG_DAYS];
  tools::logWindow(t, d, w);
  int sum = 0;
  for (int i = 0; i < tools::LOG_DAYS; i++) sum += w[i];
  char s[48];
  snprintf(s, sizeof s, "selesai      %u buku", t.finished); text(4, 24, s);
  snprintf(s, sizeof s, "14 hari      %d halaman", sum); text(4, 35, s);
  snprintf(s, sizeof s, "beruntun     %d hari", tools::streak(t, d)); text(4, 46, s);
  snprintf(s, sizeof s, "laju         %d hal/hari", tools::pace(t, d)); text(4, 57, s);
  bars(w, tools::LOG_DAYS, 4, 72, 40, 11, 2);
  text(4, 117, "14 hari lalu");
  textRight(196, 117, "hari ini");
  // finished books, newest first
  int idx[tools::MAX_BOOKS], nd = 0;
  for (int i = 0; i < t.nbooks; i++) if (t.books[i].done >= 0) idx[nd++] = i;
  for (int i = 1; i < nd; i++) {
    int x = idx[i], j = i - 1;
    while (j >= 0 && t.books[idx[j]].done < t.books[x].done) { idx[j + 1] = idx[j]; j--; }
    idx[j + 1] = x;
  }
  if (nd) {
    text(4, 132, "Di mejaku:");
    for (int i = 0; i < nd && i < 4; i++) textN(10, 143 + i * 9, t.books[idx[i]].title, 31);
  }
  bottomBar("", "OKE", "KEMBALI");
}
// the scarf KIN knits from your days: sapa = zigzag, temu = solid with holes, makna = seed stitch, baca = ribbed
static bool stitch(int r, int x, int j, bool swatch) {
  if (r == 0) return (x + j) % 4 == 0 || (x - j + 400) % 4 == 0;
  if (r == 1) return swatch ? !(j % 3 == 1 && x % 4 == 2) : !(j == 1 && x % 4 == 2);
  if (r == 2) return (x + j) % 2 == 0;
  return (swatch ? j % 3 != 1 : j != 1) && x % 2 == 0;
}
static void paintScarf() {
  display.fillScreen(GxEPD_WHITE);
  const tools::State& t = T();
  header("Syal KIN");
  spriteAt(14, 22, 2);
  const int x0 = 20, x1 = 50;
  int from = t.nrows > 36 ? t.nrows - 36 : 0, nr = t.nrows - from;
  display.fillRect(x0 - 1, 52, x1 - x0 + 2, 1, GxEPD_BLACK);
  for (int k = 0; k < nr; k++) {
    int r = t.rows[from + k], y = 53 + k * 3;
    for (int x = x0; x < x1; x++)
      for (int j = 0; j < 3; j++)
        if (stitch(r, x, j, false)) display.drawPixel(x, y + j, GxEPD_BLACK);
    display.fillRect(x0 - 1, y, 1, 3, GxEPD_BLACK);
    display.fillRect(x1, y, 1, 3, GxEPD_BLACK);
  }
  int yEnd = 53 + nr * 3;
  for (int x = x0; x < x1; x += 3) display.fillRect(x, yEnd, 1, 4, GxEPD_BLACK);
  char s[40];
  snprintf(s, sizeof s, "%u baris", t.counts[0] + t.counts[1] + t.counts[2] + t.counts[3]);
  text(66, 24, s);
  static const char* const NAMES4[4] = {"sapa", "temu", "makna", "baca"};
  for (int i = 0; i < 4; i++) {
    int y = 44 + i * 16;
    for (int x = 0; x < 10; x++)
      for (int j = 0; j < 6; j++)
        if (stitch(i, x + 66, j, true)) display.drawPixel(x + 66, y + j, GxEPD_BLACK);
    snprintf(s, sizeof s, "%s %u", NAMES4[i], t.counts[i]);
    text(82, y, s);
  }
  paragraph(66, 112, t.nrows ? "Tiap sapa, temu, dan makna jadi satu baris. Syalku makin panjang."
                             : "Syalku belum mulai. Sapa satu orang hari ini?", 6, 21);
  bottomBar("", "OKE", "KEMBALI");
}
static void paintLost() {
  display.fillScreen(GxEPD_WHITE);
  const tools::State& t = T();
  textCenter(100, 4, "HALO, PENEMU!", 2);
  spriteAt(8, 26, 2);
  text(44, 28, "Aku KIN milik");
  textN(44, 39, t.name[0] ? t.name : "seseorang", 25);
  text(44, 50, "Tolong kabari dia, ya:");
  char c[20];
  snprintf(c, sizeof c, "%.16s", t.wa[0] ? t.wa : t.ig);
  textCenter(100, 64, c, 2);
  char link[200];
  tools::lostQrText(t, link, sizeof link);
  int rx = 6;
  if (const tools::Qr* q = qr(link)) {
    int s = 92 / q->size;
    s = s < 1 ? 1 : s > 3 ? 3 : s;
    drawQr(*q, 6, 86, s);
    rx = 6 + q->size * s + 8;
  }
  paragraph(rx, 88, t.msg[0] ? t.msg : "Terima kasih sudah peduli.", 8, (198 - rx) / 6);
  hline(181);
  char prog[CHARS + 1];
  size_t ne = strlen(t.entered);
  if (ne) {
    snprintf(prog, sizeof prog, "kode: ");
    for (size_t i = 0; i < ne && i < 20; i++) strcat(prog, "*");
  } else snprintf(prog, sizeof prog, "%s", lostMsg[0] ? lostMsg : "scan QR untuk chat pemilik");
  textCenter(100, 188, prog);
}

static void paintFace(const World& W, uint16_t mv) {
  const tools::State& t = T();
  if (t.lost) paintLost();
  else if (t.face == tools::FACE_CARD) paintCard(W, true);
  else if (t.face == tools::FACE_QRIS) paintQris(true);
  else if (t.face == tools::FACE_TIME) paintTime(true);
  else paintHome(W, mv);
}

bool faceIsStatic() {
  const tools::State& t = T();
  return t.lost || t.face == tools::FACE_CARD || t.face == tools::FACE_QRIS;
}

void drawHome(const World& W, uint16_t mv, bool full) {
  startFrame(full);
  do { paintFace(W, mv); } while (display.nextPage());
}

void drawMessage(const char* title, const char* body, bool full) {
  static char lines[16][CHARS + 1];
  int n = wrap(body, lines, 15);
  startFrame(full);
  do {
    display.fillScreen(GxEPD_WHITE);
    text(4, 6, title);
    hline(17);
    for (int i = 0; i < n; i++) text(4, 26 + i * LINE_H, lines[i]);
  } while (display.nextPage());
}

// ---------- list contents ----------
static int listCount(const World& W, uint8_t id) {
  switch (id) {
    case L_TEMANI: return 6;
    case L_ARSIP: return 4;
    case L_TANYA: return 4;
    case L_DIARY: return W.ndiary;
    case L_MUSEUM: return nMuseum;
    case L_LETTERS: return nLetters;
    case L_SAKU: return 7;
    case L_BUKU: return T().nbooks + 1;
    case L_LINGKAR: return 6;
    case L_FRIENDS: return T().nfriends;
  }
  return 0;
}
static void listLabel(const World& W, uint8_t id, int i, char* out, size_t n) {
  static const char* const ARSIP[4] = {"Buku harian", "Museum", "Surat", "Kapsul waktu"};
  const tools::State& t = T();
  switch (id) {
    case L_TEMANI: snprintf(out, n, "%s", i < 4 ? RITUAL_NAME[i] : i == 4 ? "Tanya KIN" : "Soul Link"); break;
    case L_ARSIP: snprintf(out, n, "%s", ARSIP[i]); break;
    case L_TANYA: snprintf(out, n, "%s", QUESTION[i]); break;
    case L_DIARY: {
      const Entry& e = W.diary[i];
      snprintf(out, n, "H%lu %s%s", (unsigned long)relDay(W, e.t), KIND_NAME[e.kind], (e.flags & 1) ? " *" : "");
      break;
    }
    case L_MUSEUM: {
      int k = museumIdx[i];
      snprintf(out, n, "%s%s", isDusty(W, k) ? "~ " : "", OBJ_NAME[k]);
      break;
    }
    case L_LETTERS: {
      const Entry& e = W.diary[lettersIdx[i]];
      snprintf(out, n, "H%lu %s", (unsigned long)relDay(W, e.t), (e.flags & 1) ? "belum dibalas" : "dibalas");
      break;
    }
    case L_SAKU:
      if (i < 6) snprintf(out, n, "%s", SAKU[i]);
      else snprintf(out, n, "Wajah layar: %s", FACE_NAMES[t.face & 3]);
      break;
    case L_BUKU:
      if (i == t.nbooks) snprintf(out, n, "Statistik baca");
      else if (t.books[i].done >= 0) snprintf(out, n, "v %s", t.books[i].title);
      else snprintf(out, n, "%d%% %s", t.books[i].page * 100 / t.books[i].total, t.books[i].title);
      break;
    case L_LINGKAR:
      if (i < 5) snprintf(out, n, "%s", LINGKAR[i]);
      else snprintf(out, n, "Kenalan (%u)", t.nfriends);
      break;
    case L_FRIENDS: snprintf(out, n, "%s", t.friends[i].name); break;
  }
}
static const char* listTitle(const World& W, uint8_t id) {
  static char t[32];
  switch (id) {
    case L_TEMANI: return "Temani";
    case L_ARSIP: return "Rak dekat pintu";
    case L_TANYA: return "Tanya KIN";
    case L_DIARY: snprintf(t, sizeof t, "Buku harian %d/12", W.ndiary); return t;
    case L_MUSEUM: snprintf(t, sizeof t, "Museum %d/22", nMuseum); return t;
    case L_LETTERS: return "Surat";
    case L_SAKU: return "Saku";
    case L_BUKU: return "Buku";
    case L_LINGKAR: return "Lingkar";
    case L_FRIENDS: return "Kenalan";
  }
  return "";
}

// text view content
static int textActions(const World& W, const View& v, const char* const** acts) {
  const tools::State& t = T();
  if (v.id == T_ENTRY) {
    const Entry& e = W.diary[v.param];
    if (e.kind == SURAT && (e.flags & 1)) { *acts = REPLY_TEXT; return 3; }
  }
  if (v.id == T_CAPSULE && !W.capOn) { *acts = CAPSULE_TEXT; return 3; }
  if (v.id == T_SAPA && t.sapaDay != today()) { *acts = SAPA_ACTS; return t.npeople ? 2 : 1; }
  if (v.id == T_MAKNA && t.maknaDay != today()) { *acts = tools::MAKNA_A; return 3; }
  if (v.id == T_LOSTINFO && tools::hasContact(t)) { *acts = LOST_ACTS; return 1; }
  return 0;
}
static void textContent(const World& W, const View& v, char* title, size_t tn, char* body, size_t bn) {
  const tools::State& t = T();
  int32_t d = today();
  switch (v.id) {
    case T_NOTE: snprintf(title, tn, "%s", noteTitle); snprintf(body, bn, "%s", noteBody); return;
    case T_ENTRY: {
      const Entry& e = W.diary[v.param];
      snprintf(title, tn, "%s - hari %lu", KIND_NAME[e.kind], (unsigned long)relDay(W, e.t));
      char x[320];
      entryText(W, e, x, sizeof x);
      if (replyText(e)[0]) snprintf(body, bn, "%s\n\nBalasanmu: %s", x, replyText(e));
      else snprintf(body, bn, "%s", x);
      return;
    }
    case T_CAPSULE:
      snprintf(title, tn, "Kapsul waktu");
      if (W.capOn) snprintf(body, bn, "Sedang kusimpan di bawah bantal. Sampai di hari ke-%u.\n\n\"%s\"", W.capMade + 30, CAPSULE_TEXT[W.capMsg % 3]);
      else snprintf(body, bn, "Titipkan satu kalimat untuk dirimu 30 hari lagi.");
      return;
    case T_SAPA: {
      snprintf(title, tn, "Sapa hari ini");
      if (t.sapaDay == d) { snprintf(body, bn, "Sudah menyapa hari ini. Syalku bertambah satu baris.\n\nBesok aku pilihkan orang lain."); return; }
      char x[200];
      int who = tools::sapaPick(t, d, W.seed, x, sizeof x);
      if (who < 0) { snprintf(body, bn, "%s", x); return; }
      int ds = tools::daysSince(t.people[who], d);
      if (ds < 0) snprintf(body, bn, "%s\n\nKamu belum pernah menyapa lewat aku.", x);
      else snprintf(body, bn, "%s\n\nTerakhir menyapa: %d hari lalu.", x, ds);
      return;
    }
    case T_MAKNA: {
      snprintf(title, tn, "Makna malam ini");
      char sum[80];
      snprintf(sum, sizeof sum, "Memberi %u, menikmati %u, bertahan %u.", t.makna[0], t.makna[1], t.makna[2]);
      if (t.maknaDay == d) snprintf(body, bn, "Sudah kamu jawab hari ini.\n\nSejauh ini: %s", sum);
      else snprintf(body, bn, "%s\n\nSejauh ini: %s", tools::maknaQuestion(d, W.seed), sum);
      return;
    }
    case T_LOSTINFO:
      snprintf(title, tn, "Mode hilang");
      if (!tools::hasContact(t))
        snprintf(body, bn, "Isi nomor WA atau IG di Meja KIN dulu. Tanpa kontak, penemu tidak tahu harus menghubungi siapa.");
      else
        snprintf(body, bn, "Kalau aku tidak disentuh %u jam, aku memasang tanda \"kembalikan aku\" dengan kontak dan QR-mu. "
                 "Buka lagi dengan kode %u tombol yang kamu atur di Meja KIN.", t.lostHours, (unsigned)strlen(t.key));
      return;
  }
}

static void paintView(const World& W) {
  const View& v = stack[depth - 1];
  switch (v.id) {
    case V_CARD: paintCard(W, false); return;
    case V_QRIS: paintQris(false); return;
    case V_TIME: paintTime(false); return;
    case V_BOOK: paintBook(W, v); return;
    case V_READSTATS: paintReadStats(); return;
    case V_SCARF: paintScarf(); return;
  }
  display.fillScreen(GxEPD_WHITE);
  if (isList(v.id)) {
    header(listTitle(W, v.id));
    int count = listCount(W, v.id), maxRows = 10;
    int start = v.sel >= maxRows ? v.sel - maxRows + 1 : 0;
    char label[CHARS + 1];
    for (int r = 0; r < maxRows && start + r < count; r++) {
      int i = start + r, y = 22 + r * ROW_H;
      listLabel(W, v.id, i, label, sizeof label);
      if (i == v.sel) { display.fillRect(0, y, W_PX, ROW_H - 1, GxEPD_BLACK); text(6, y + 3, label, true); }
      else text(6, y + 3, label);
    }
    if (!count) text(6, 26, "kosong");
    bottomBar("TURUN", "PILIH", "KEMBALI");
    return;
  }
  static char title[48], body[420], lines[18][CHARS + 1];
  textContent(W, v, title, sizeof title, body, sizeof body);
  const char* const* acts = nullptr;
  int na = textActions(W, v, &acts);
  int bodyBottom = 178 - na * ROW_H;
  int n = wrap(body, lines, 18), cap = (bodyBottom - 22) / LINE_H;
  header(title);
  for (int i = 0; i < cap && v.scroll + i < n; i++) text(4, 23 + i * LINE_H, lines[v.scroll + i]);
  bool more = n > v.scroll + cap;
  if (more) text(188, bodyBottom - LINE_H, "..");
  for (int i = 0; i < na; i++) {
    int y = bodyBottom + i * ROW_H;
    char a[CHARS + 1];
    snprintf(a, sizeof a, "%.31s", acts[i]);
    if (i == v.sel) { display.fillRect(0, y, W_PX, ROW_H - 1, GxEPD_BLACK); text(6, y + 3, a, true); }
    else { hline(y); text(6, y + 3, a); }
  }
  bottomBar(more ? "GULIR" : (na > 1 ? "TURUN" : ""), na ? "PILIH" : "OKE", "KEMBALI");
}

void redraw(const World& W) {
  startFrame(false);
  do {
    if (depth == 0) paintFace(W, kinBatteryMv());
    else paintView(W);
  } while (display.nextPage());
}

// ---------- navigation ----------
static void push(uint8_t id, int8_t param = 0) {
  if (depth < 6) stack[depth++] = View{id, 0, 0, param};
}
static void pop() { if (depth > 0) depth--; }
static void pushNote(const char* title, const char* body) {
  snprintf(noteTitle, sizeof noteTitle, "%s", title);
  snprintf(noteBody, sizeof noteBody, "%s", body);
  push(T_NOTE);
}
static void note(const char* title, const char* body) {
  depth = 0;
  pushNote(title, body);
}
bool atHome() { return depth == 0; }
void goHome() { depth = 0; }

static void refreshIndexes(const World& W) {
  nLetters = 0;
  for (int i = 0; i < W.ndiary; i++) if (W.diary[i].kind == SURAT) lettersIdx[nLetters++] = i;
  nMuseum = 0;
  // oldest first
  int order[NOBJ], no = 0;
  for (int k = 0; k < NOBJ; k++) if (W.museum[k].n) order[no++] = k;
  for (int i = 1; i < no; i++) {
    int x = order[i], j = i - 1;
    while (j >= 0 && W.museum[order[j]].day > W.museum[x].day) { order[j + 1] = order[j]; j--; }
    order[j + 1] = x;
  }
  for (int i = 0; i < no; i++) museumIdx[nMuseum++] = order[i];
}

static void chooseList(World& W, View& v) {
  uint32_t now = kinNowMinutes();
  int32_t d = (int32_t)dayOf(now);
  tools::State& t = T();
  char buf[420];
  switch (v.id) {
    case L_TEMANI:
      if (v.sel < 4) {
        RitualResult r = ritual(W, now, v.sel);
        storage::logAction(now, storage::OP_RITUAL, v.sel);
        kinWorldChanged();
        if (r.code == 1) snprintf(buf, sizeof buf, "%s", NOT_SLEEPY);
        else if (r.kept >= 0) snprintf(buf, sizeof buf, "%s Ia menyimpan %s.", RITUAL_SAY[v.sel], OBJ_NAME[r.kept]);
        else snprintf(buf, sizeof buf, "%s", RITUAL_SAY[v.sel]);
        note("Di kamar", buf);
      } else if (v.sel == 4) {
        push(L_TANYA);
      } else {
        soullink::run(W, buf, sizeof buf);
        kinWorldChanged();
        note("Soul Link", buf);
      }
      return;
    case L_ARSIP:
      refreshIndexes(W);
      if (v.sel == 0) push(L_DIARY);
      else if (v.sel == 1) push(L_MUSEUM);
      else if (v.sel == 2) push(L_LETTERS);
      else push(T_CAPSULE);
      return;
    case L_TANYA:
      ask(W, now, v.sel, buf, sizeof buf);
      storage::logAction(now, storage::OP_ASK, v.sel);
      kinWorldChanged();
      pushNote(QUESTION[v.sel], buf);
      return;
    case L_DIARY:
      if (v.sel < W.ndiary) push(T_ENTRY, (int8_t)v.sel);
      return;
    case L_LETTERS:
      if (v.sel < nLetters) push(T_ENTRY, (int8_t)lettersIdx[v.sel]);
      return;
    case L_MUSEUM: {
      if (v.sel >= nMuseum) return;
      int k = museumIdx[v.sel];
      bool dusty = openObject(W, now, k);
      storage::logAction(now, storage::OP_OPEN, (uint8_t)k);
      kinWorldChanged();
      const Obj& m = W.museum[k];
      snprintf(buf, sizeof buf, "%s\n\nHari ke-%lu - %s\nDipegang %u kali%s", OBJ_NOTE[k],
               (unsigned long)(m.day - dayOf(W.birth) + 1), SRC_NAME[m.src], m.n, dusty ? "\n\nBerdebu. Kubersihkan sekarang." : "");
      pushNote(OBJ_NAME[k], buf);
      return;
    }
    case L_SAKU: {
      static const uint8_t TO[6] = {V_CARD, V_QRIS, V_TIME, L_BUKU, L_LINGKAR, T_LOSTINFO};
      if (v.sel < 6) push(TO[v.sel]);
      else t.face = (uint8_t)((t.face + 1) % 4);
      return;
    }
    case L_BUKU:
      if (v.sel < t.nbooks) push(V_BOOK, (int8_t)v.sel);
      else push(V_READSTATS);
      return;
    case L_LINGKAR:
      if (v.sel == 0) push(T_SAPA);
      else if (v.sel == 1) push(T_MAKNA);
      else if (v.sel == 2) pushNote("Jalan kagum", tools::kagumText(d, W.seed));
      else if (v.sel == 3) push(V_SCARF);
      else if (v.sel == 4) { soullink::meet(W, t, buf, sizeof buf); pushNote("Temu", buf); }
      else push(L_FRIENDS);
      return;
    case L_FRIENDS: {
      if (v.sel >= t.nfriends) return;
      const tools::Friend& f = t.friends[v.sel];
      int k = snprintf(buf, sizeof buf, "%s\n\nBertemu hari ke-%lu.", f.handle, (unsigned long)relDay(W, (uint32_t)f.day * 1440u));
      if (f.reading[0]) snprintf(buf + k, sizeof buf - k, "\nSedang membaca: %s", f.reading);
      pushNote(f.name, buf);
      return;
    }
  }
}

static void chooseAction(World& W, View& v) {
  uint32_t now = kinNowMinutes();
  int32_t d = (int32_t)dayOf(now);
  tools::State& t = T();
  switch (v.id) {
    case T_ENTRY:
      if (reply(W, now, v.param, v.sel)) {
        storage::logAction(now, storage::OP_REPLY, (uint8_t)(v.param | (v.sel << 4)));
        kinWorldChanged();
        v.sel = 0;
      }
      return;
    case T_CAPSULE:
      if (capsule(W, now, v.sel)) {
        storage::logAction(now, storage::OP_CAPSULE, v.sel);
        kinWorldChanged();
        char buf[120];
        snprintf(buf, sizeof buf, "Kulipat dan kuselipkan di bawah bantal. Sampai jumpa di hari ke-%u.", W.capMade + 30);
        note("Kapsul waktu", buf);
      }
      return;
    case T_SAPA: {
      if (v.sel == 1) { t.sapaSkip++; return; }
      char x[200];
      int who = tools::sapaPick(t, d, W.seed, x, sizeof x);
      if (tools::sapaDone(t, d, who)) { pop(); pushNote("Sapa", tools::SAPA_SAY[mix2(W.seed, (uint32_t)d, 0x5c) % 3]); }
      return;
    }
    case T_MAKNA: {
      int a = v.sel;
      if (tools::maknaAnswer(t, d, a)) { pop(); pushNote("Makna", tools::MAKNA_SAY[a]); }
      return;
    }
    case T_LOSTINFO:
      tools::setLost(t, now, true);
      lostMsg[0] = 0;
      depth = 0;
      return;
  }
}

static void bookPress(View& v, char btn) {
  tools::State& t = T();
  tools::Book& b = t.books[v.param];
  if (btn == 'C' || b.done >= 0) { pop(); return; }
  if (btn == 'A') { v.sel = (uint8_t)((v.sel + 1) % 3); return; }
  int n = v.sel == 0 ? 1 : v.sel == 1 ? 10 : b.total;
  if (tools::readPages(t, today(), v.param, n) == 1) {
    char buf[160];
    snprintf(buf, sizeof buf, "\"%s\" selesai. Buku ke-%u. Kutaruh di meja kamarku supaya aku ikut membacanya.", b.title, t.finished);
    pushNote("Selesai!", buf);
  }
}

static void lostPress(char btn) {
  tools::State& t = T();
  uint32_t now = kinNowMinutes();
  int r = tools::lostPress(t, btn);
  snprintf(lostMsg, sizeof lostMsg, "%s", r < 0 ? "kode salah" : "");
  if (r <= 0) return;
  t.lastPress = now;
  char buf[420];
  int k = snprintf(buf, sizeof buf, "Aku senang kamu menemukanku.");
  if (!t.ntrail) snprintf(buf + k, sizeof buf - k, "\n\nSelama hilang aku tidak dipindahkan.");
  else {
    k += snprintf(buf + k, sizeof buf - k, "\n\nSelama hilang aku dipindahkan %u kali:", t.ntrail);
    for (int i = 0; i < t.ntrail && k < (int)sizeof buf - 24; i++) {
      char hm[8];
      tools::hhmm((int)(t.trail[i] % 1440), hm, sizeof hm);
      k += snprintf(buf + k, sizeof buf - k, "\n- %s %s", tools::DAY_NAMES[tools::weekday((int32_t)dayOf(t.trail[i]))], hm);
    }
  }
  note("Selamat datang kembali", buf);
}

static bool pressInner(char btn, World& W) {
  tools::State& t = T();
  uint32_t now = kinNowMinutes();
  if (t.lost && depth == 0) { lostPress(btn); return depth > 0; }
  toolstore::pressed(now);
  if (depth == 0) {
    poke(W, now);
    storage::logAction(now, storage::OP_POKE, 0);
    kinWorldChanged();
    if (btn == 'A') push(L_TEMANI);
    else if (btn == 'B') push(L_ARSIP);
    else push(L_SAKU);
    return true;
  }
  View& v = stack[depth - 1];
  if (v.id == V_BOOK) { bookPress(v, btn); return depth > 0; }
  if (isCustom(v.id)) {
    if (btn == 'C' || (btn == 'B' && (v.id == V_READSTATS || v.id == V_SCARF))) pop();
    else if (btn == 'B') {
      uint8_t f = v.id == V_CARD ? tools::FACE_CARD : v.id == V_QRIS ? tools::FACE_QRIS : tools::FACE_TIME;
      t.face = t.face == f ? tools::FACE_ROOM : f;
    }
    return depth > 0;
  }
  if (btn == 'C') { pop(); return depth > 0; }
  if (isList(v.id)) {
    int count = listCount(W, v.id);
    if (btn == 'A' && count) v.sel = (uint8_t)((v.sel + 1) % count);
    if (btn == 'B' && count) chooseList(W, v);
    return depth > 0;
  }
  // text view
  const char* const* acts = nullptr;
  int na = textActions(W, v, &acts);
  if (btn == 'A') {
    static char tt[48], b[420], lines[18][CHARS + 1];
    textContent(W, v, tt, sizeof tt, b, sizeof b);
    int n = wrap(b, lines, 18), cap = (178 - na * ROW_H - 22) / LINE_H;
    if (n > v.scroll + cap) v.scroll++;
    else if (na > 1) v.sel = (uint8_t)((v.sel + 1) % na);
  } else if (btn == 'B') {
    if (na) chooseAction(W, v);
    else pop();
  }
  return depth > 0;
}

bool press(char btn, World& W) {
  bool r = pressInner(btn, W);
  toolstore::touch();  // tools may have changed; saved once before sleep
  return r;
}

}  // namespace ui
