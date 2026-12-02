#include "ui.h"

#include <GxEPD2_BW.h>
#include <SPI.h>

#include "art.h"
#include "config.h"
#include "hal.h"
#include "soullink.h"
#include "storage.h"

using namespace kin;

namespace ui {

static GxEPD2_BW<GxEPD2_154_D67, GxEPD2_154_D67::HEIGHT> display(
    GxEPD2_154_D67(PIN_EPD_CS, PIN_EPD_DC, PIN_EPD_RST, PIN_EPD_BUSY));

static const int W_PX = 200, H_PX = 200, CHARS = 32, LINE_H = 10, ROW_H = 14;
static uint8_t partialCount = 0;

// ---------- views ----------
enum ViewId : uint8_t { L_TEMANI, L_ARSIP, L_TANYA, L_DIARY, L_MUSEUM, L_LETTERS, T_NOTE, T_ENTRY, T_CAPSULE };
struct View { uint8_t id, sel, scroll; int8_t param; };
static View stack[6];
static int depth = 0;  // 0 = home
static char noteTitle[40];
static char noteBody[420];

static int lettersIdx[DIARY], nLetters = 0;
static int museumIdx[NOBJ], nMuseum = 0;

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
static void text(int x, int y, const char* s, bool inverse = false) {
  display.setTextColor(inverse ? GxEPD_WHITE : GxEPD_BLACK);
  display.setCursor(x, y);
  display.print(s);
}
static void textCenter(int cx, int y, const char* s) { text(cx - (int)strlen(s) * 3, y, s); }

// word wrap into fixed lines, returns number of lines
static int wrap(const char* s, char lines[][CHARS + 1], int maxLines) {
  int n = 0, len = 0;
  char cur[CHARS + 1] = "";
  const char* p = s;
  while (*p && n < maxLines) {
    if (*p == '\n') { strcpy(lines[n++], cur); cur[0] = 0; len = 0; p++; continue; }
    const char* w = p;
    while (*p && *p != ' ' && *p != '\n') p++;
    int wl = (int)(p - w);
    if (wl > CHARS) wl = CHARS;
    if (len && len + 1 + wl > CHARS) { strcpy(lines[n++], cur); cur[0] = 0; len = 0; if (n >= maxLines) break; }
    if (len) cur[len++] = ' ';
    memcpy(cur + len, w, wl);
    len += wl;
    cur[len] = 0;
    while (*p == ' ') p++;
  }
  if (len && n < maxLines) strcpy(lines[n++], cur);
  return n;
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
  display.drawFastHLine(0, 15, W_PX, GxEPD_BLACK);
}

static void bottomBar(const char* a, const char* b, const char* c) {
  display.drawFastHLine(0, 181, W_PX, GxEPD_BLACK);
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

static void startFrame(bool full) {
  if (full || partialCount >= FULL_REFRESH_EVERY) { display.setFullWindow(); partialCount = 0; }
  else { display.setPartialWindow(0, 0, W_PX, H_PX); partialCount++; }
  display.firstPage();
}

// ---------- screens ----------
static void paintHome(const World& W, uint16_t mv) {
  display.fillScreen(GxEPD_WHITE);
  topBar(W, mv);
  art::drawScene(display, W, GxEPD_BLACK, GxEPD_WHITE);
  int act = activity(W);
  char buf[40];
  if (hal::usbPowered()) snprintf(buf, sizeof buf, "baterai sedang diisi");
  else if (mv && mv < BAT_LOW_MV) snprintf(buf, sizeof buf, "mengantuk... isi daya, ya");
  else snprintf(buf, sizeof buf, "%s", ACTIVITY[act]);
  text(4, 147, buf);
  meter(4, 163, "teh", W.warmth);
  meter(104, 163, "rehat", W.rest);
  if (firstUnanswered(W) >= 0) text(178, 147, "[*]");
  bottomBar("TEMANI", "ARSIP", "TANYA");
}

void drawHome(const World& W, uint16_t mv, bool full) {
  startFrame(full);
  do { paintHome(W, mv); } while (display.nextPage());
}

void drawMessage(const char* title, const char* body, bool full) {
  static char lines[16][CHARS + 1];
  int n = wrap(body, lines, 15);
  startFrame(full);
  do {
    display.fillScreen(GxEPD_WHITE);
    text(4, 6, title);
    display.drawFastHLine(0, 17, W_PX, GxEPD_BLACK);
    for (int i = 0; i < n; i++) text(4, 26 + i * LINE_H, lines[i]);
  } while (display.nextPage());
}

// ---------- list contents ----------
static int listCount(const World& W, uint8_t id) {
  switch (id) {
    case L_TEMANI: return 5;
    case L_ARSIP: return 4;
    case L_TANYA: return 4;
    case L_DIARY: return W.ndiary;
    case L_MUSEUM: return nMuseum;
    case L_LETTERS: return nLetters;
  }
  return 0;
}
static void listLabel(const World& W, uint8_t id, int i, char* out, size_t n) {
  static const char* const ARSIP[4] = {"Buku harian", "Museum", "Surat", "Kapsul waktu"};
  switch (id) {
    case L_TEMANI: snprintf(out, n, "%s", i < 4 ? RITUAL_NAME[i] : "Soul Link"); break;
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
  }
  return "";
}

// text view content
static int textActions(const World& W, const View& v, const char* acts[3]) {
  if (v.id == T_ENTRY) {
    const Entry& e = W.diary[v.param];
    if (e.kind == SURAT && (e.flags & 1)) { for (int i = 0; i < 3; i++) acts[i] = REPLY_TEXT[i]; return 3; }
  }
  if (v.id == T_CAPSULE && !W.capOn) { for (int i = 0; i < 3; i++) acts[i] = CAPSULE_TEXT[i]; return 3; }
  return 0;
}
static void textContent(const World& W, const View& v, char* title, size_t tn, char* body, size_t bn) {
  if (v.id == T_NOTE) { snprintf(title, tn, "%s", noteTitle); snprintf(body, bn, "%s", noteBody); return; }
  if (v.id == T_ENTRY) {
    const Entry& e = W.diary[v.param];
    snprintf(title, tn, "%s - hari %lu", KIND_NAME[e.kind], (unsigned long)relDay(W, e.t));
    char t[320];
    entryText(W, e, t, sizeof t);
    if (replyText(e)[0]) snprintf(body, bn, "%s\n\nBalasanmu: %s", t, replyText(e));
    else snprintf(body, bn, "%s", t);
    return;
  }
  if (v.id == T_CAPSULE) {
    snprintf(title, tn, "Kapsul waktu");
    if (W.capOn) snprintf(body, bn, "Sedang kusimpan di bawah bantal. Sampai di hari ke-%u.\n\n\"%s\"", W.capMade + 30, CAPSULE_TEXT[W.capMsg % 3]);
    else snprintf(body, bn, "Titipkan satu kalimat untuk dirimu 30 hari lagi.");
  }
}

static void paintView(const World& W) {
  const View& v = stack[depth - 1];
  display.fillScreen(GxEPD_WHITE);
  if (v.id <= L_LETTERS) {
    text(4, 6, listTitle(W, v.id));
    display.drawFastHLine(0, 17, W_PX, GxEPD_BLACK);
    int count = listCount(W, v.id), maxRows = 10;
    int start = v.sel >= maxRows ? v.sel - maxRows + 1 : 0;
    char label[40];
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
  const char* acts[3];
  int na = textActions(W, v, acts);
  int bodyBottom = 178 - na * ROW_H;
  int n = wrap(body, lines, 18), cap = (bodyBottom - 22) / LINE_H;
  text(4, 6, title);
  display.drawFastHLine(0, 17, W_PX, GxEPD_BLACK);
  for (int i = 0; i < cap && v.scroll + i < n; i++) text(4, 23 + i * LINE_H, lines[v.scroll + i]);
  bool more = n > v.scroll + cap;
  if (more) text(188, bodyBottom - LINE_H, "..");
  for (int i = 0; i < na; i++) {
    int y = bodyBottom + i * ROW_H;
    char a[CHARS + 1];
    snprintf(a, sizeof a, "%.31s", acts[i]);
    if (i == v.sel) { display.fillRect(0, y, W_PX, ROW_H - 1, GxEPD_BLACK); text(6, y + 3, a, true); }
    else { display.drawFastHLine(0, y, W_PX, GxEPD_BLACK); text(6, y + 3, a); }
  }
  bottomBar(more ? "GULIR" : (na > 1 ? "TURUN" : ""), na ? "PILIH" : "OKE", "KEMBALI");
}

void redraw(const World& W) {
  startFrame(false);
  do {
    if (depth == 0) paintHome(W, kinBatteryMv());
    else paintView(W);
  } while (display.nextPage());
}

// ---------- navigation ----------
static void push(uint8_t id, int8_t param = 0) {
  if (depth < 6) stack[depth++] = View{id, 0, 0, param};
}
static void pop() { if (depth > 0) depth--; }
static void note(const char* title, const char* body) {
  snprintf(noteTitle, sizeof noteTitle, "%s", title);
  snprintf(noteBody, sizeof noteBody, "%s", body);
  depth = 0;
  push(T_NOTE);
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
      snprintf(noteTitle, sizeof noteTitle, "%s", QUESTION[v.sel]);
      snprintf(noteBody, sizeof noteBody, "%s", buf);
      push(T_NOTE);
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
      snprintf(noteTitle, sizeof noteTitle, "%s", OBJ_NAME[k]);
      snprintf(noteBody, sizeof noteBody, "%s\n\nHari ke-%lu - %s\nDipegang %u kali%s", OBJ_NOTE[k],
               (unsigned long)(m.day - dayOf(W.birth) + 1), SRC_NAME[m.src], m.n, dusty ? "\n\nBerdebu. Kubersihkan sekarang." : "");
      push(T_NOTE);
      return;
    }
  }
}

static void chooseAction(World& W, View& v) {
  uint32_t now = kinNowMinutes();
  if (v.id == T_ENTRY) {
    if (reply(W, now, v.param, v.sel)) {
      storage::logAction(now, storage::OP_REPLY, (uint8_t)(v.param | (v.sel << 4)));
      kinWorldChanged();
      v.sel = 0;
    }
  } else if (v.id == T_CAPSULE) {
    if (capsule(W, now, v.sel)) {
      storage::logAction(now, storage::OP_CAPSULE, v.sel);
      kinWorldChanged();
      char buf[120];
      snprintf(buf, sizeof buf, "Kulipat dan kuselipkan di bawah bantal. Sampai jumpa di hari ke-%u.", W.capMade + 30);
      note("Kapsul waktu", buf);
    }
  }
}

bool press(char btn, World& W) {
  if (depth == 0) {
    uint32_t now = kinNowMinutes();
    poke(W, now);
    storage::logAction(now, storage::OP_POKE, 0);
    kinWorldChanged();
    if (btn == 'A') push(L_TEMANI);
    else if (btn == 'B') push(L_ARSIP);
    else push(L_TANYA);
    return true;
  }
  View& v = stack[depth - 1];
  if (btn == 'C') { pop(); return depth > 0; }
  if (v.id <= L_LETTERS) {
    int count = listCount(W, v.id);
    if (btn == 'A' && count) v.sel = (uint8_t)((v.sel + 1) % count);
    if (btn == 'B' && count) chooseList(W, v);
    return depth > 0;
  }
  // text view
  const char* acts[3];
  int na = textActions(W, v, acts);
  if (btn == 'A') {
    static char t[48], b[420], lines[18][CHARS + 1];
    textContent(W, v, t, sizeof t, b, sizeof b);
    int n = wrap(b, lines, 18), cap = (178 - na * ROW_H - 22) / LINE_H;
    if (n > v.scroll + cap) v.scroll++;
    else if (na > 1) v.sel = (uint8_t)((v.sel + 1) % na);
  } else if (btn == 'B') {
    if (na) chooseAction(W, v);
    else pop();
  }
  return depth > 0;
}

}  // namespace ui
