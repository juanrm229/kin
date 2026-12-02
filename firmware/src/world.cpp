// KIN world engine v1 (C++ port of web/world.js). Keep both in sync.
#include "world.h"

#include <stdio.h>
#include <string.h>

namespace kin {

const char* const OBJ_NAME[NOBJ] = {
    "cangkir enamel", "sendok seng", "toples gula", "bangku pendek", "bantal tambal", "selimut kotak",
    "daun ketapang", "batu licin", "ranting bercabang", "lentera kecil", "bintang kertas", "jam pasir",
    "tiket dermaga", "kerang pucat", "peta lipat", "kancing kayu", "kunci kecil", "amplop tanpa nama",
    "payung kecil", "perahu kertas", "bulu camar", "kartu pos senja"};
const char* const OBJ_NOTE[NOBJ] = {
    "Ada bekas teh di bibirnya.",
    "Bengkok sedikit. Masih dipakai tiap pagi.",
    "Tutupnya berbunyi klik kalau ditutup pelan.",
    "Satu kaki lebih pendek. Kami ganjal dengan kertas.",
    "Tambalannya berbentuk bulan sabit.",
    "Kotak birunya tinggal tiga.",
    "Merah di ujung, masih hijau di tengah.",
    "Pas di genggaman. Hangat kalau kena matahari.",
    "Kalau dibalik, mirip huruf Y.",
    "Nyalanya muat di telapak tangan.",
    "Lipatan terakhirnya miring.",
    "Pasirnya selalu habis sebelum aku mengantuk.",
    "Tintanya luntur. Jam berangkat masih terbaca.",
    "Kalau ditempel ke telinga, terdengar hujan.",
    "Ada jalan yang kugambar sendiri dengan pensil.",
    "Kutemukan di sela papan lantai.",
    "Belum tahu pintunya yang mana.",
    "Isinya cuma gambar jendela.",
    "Datang di hari hujan pertama. Gagangnya bambu.",
    "Titipan teman. Lambungnya ditulisi nama sungai.",
    "Titipan teman. Masih bau garam.",
    "Titipan teman. Gambarnya jembatan saat matahari turun."};
const uint8_t OBJ_POOL[NOBJ] = {0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 5, 6, 7, 7, 7};
const char* const SRC_NAME[5] = {"ritual", "jalan bersama", "temuan", "musim", "titipan"};
const char* const NAMES[16] = {"Laut", "Senja", "Kabut", "Rimba", "Pasir", "Bulan", "Embun", "Ombak",
                               "Tanjung", "Teluk", "Ilalang", "Gerimis", "Pelangi", "Damar", "Kenari", "Sagu"};
const char* const KIND_NAME[9] = {"Pindahan", "Museum", "Mimpi", "Surat", "Kepulangan",
                                  "Jalan bersama", "Soul Link", "Musim", "Kapsul waktu"};
const char* const RITUAL_NAME[4] = {"Seduh teh", "Duduk bersama", "Jalan sebentar", "Tidurkan"};
const char* const RITUAL_SAY[4] = {"Dua cangkir. Yang dekat jendela untukmu.",
                                   "Kita duduk sampai air di talang berhenti.",
                                   "Sepatunya sudah di depan pintu.", "Lampu kamar kupadamkan dulu."};
const char* const NOT_SLEEPY = "Belum mengantuk. Matahari masih tinggi.";
static const char* const RIT_HOME[4] = {"minum teh", "duduk bersama", "jalan sebentar", "tidur nyenyak"};
const char* const REPLY_TEXT[3] = {"Aku juga kangen.", "Ceritakan yang lucu.", "Pelan-pelan saja."};
static const char* const TONE_LINES[3] = {
    "Terima kasih sudah sering pulang.",
    "Aku latihan bersiul. Belum berhasil, tapi burung di talang menoleh.",
    "Hari ini pelan. Aku suka hari yang pelan."};
static const char* const LETTERS[4] = {
    "Kuseduh satu cangkir lagi. Aku ingat kamu suka menunggu sampai hangat.",
    "Bangkunya kugeser sedikit. Sekarang dua pasang kaki bisa kena matahari.",
    "Tadi aku lewat dermaga. Ada papan yang berbunyi persis seperti langkahmu.",
    "Aku menghitung genteng yang bocor. Tinggal satu. Kubiarkan, bunyinya enak."};
// %s = object name
static const char* const DREAMS[5] = {
    "Di tidurku, uap dari %s menjadi tangga.", "Aku bermimpi %s hanyut pelan sampai ke bulan.",
    "Dalam mimpi, %s bisa bicara. Suaranya mirip suaramu.",
    "Aku bermimpi kamar ini punya pintu kedua. Di depannya ada %s.",
    "Semalam %s dari seorang teman muncul di mimpiku. Kami berlayar di atas meja."};
const char* const CAPSULE_TEXT[3] = {"Semoga kamu masih jalan pagi.", "Ingat hari ini, dan bahwa kita baik-baik saja.",
                                     "Apa pun yang terjadi, pulang dulu."};
const char* const QUESTION[4] = {"Di mana rumah?", "Apa yang paling diingat?", "Kamu takut lupa?",
                                 "Kalau aku pergi lama?"};
const char* const ACTIVITY[6] = {"tidur", "menunggu air panas", "membaca di jendela",
                                 "merapikan rak", "menyiram tanaman", "menulis surat"};

static const uint32_t AWAY_MIN = 2160, DUST_MIN = 43200, CAPSULE_MIN = 43200;
static const int32_t MAX_CATCHUP_DAYS = 60;

// ---------- math ----------
uint32_t mix(uint32_t seed, const uint32_t* xs, int n) {
  uint32_t x = seed;
  for (int i = 0; i < n; i++) {
    x ^= (xs[i] + 0x9e3779b9u + (x << 6) + (x >> 2));
    x = (x ^ (x >> 16)) * 0x85ebca6bu;
    x = (x ^ (x >> 13)) * 0xc2b2ae35u;
    x ^= x >> 16;
  }
  return x;
}
uint32_t mix1(uint32_t s, uint32_t a) { return mix(s, &a, 1); }
uint32_t mix2(uint32_t s, uint32_t a, uint32_t b) { uint32_t v[2] = {a, b}; return mix(s, v, 2); }
uint32_t mix3(uint32_t s, uint32_t a, uint32_t b, uint32_t c) { uint32_t v[3] = {a, b, c}; return mix(s, v, 3); }

static int64_t fdiv(int64_t a, int64_t b) { int64_t q = a / b; if ((a % b != 0) && ((a < 0) != (b < 0))) q--; return q; }

void dateOf(int32_t D, int* y, int* m, int* d) {
  int64_t z = (int64_t)D + 20454 + 719468;
  int64_t era = fdiv(z, 146097), doe = z - era * 146097;
  int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  int64_t mp = (5 * doy + 2) / 153;
  *d = (int)(doy - (153 * mp + 2) / 5 + 1);
  *m = (int)(mp < 10 ? mp + 3 : mp - 9);
  *y = (int)(yoe + era * 400 + (*m <= 2 ? 1 : 0));
}

uint32_t minutesFrom(int y, int mo, int d, int h, int mi) {
  int64_t yy = y - (mo <= 2 ? 1 : 0);
  int64_t era = fdiv(yy, 400), yoe = yy - era * 400;
  int64_t doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  int64_t days = era * 146097 + doe - 719468 - 20454;
  if (days < 0) return 0;
  return (uint32_t)(days * 1440 + h * 60 + mi);
}

static bool isWet(uint32_t D) { int y, m, d; dateOf((int32_t)D, &y, &m, &d); return m >= 11 || m <= 5; }
bool isRainy(const World& W, uint32_t D) { return mix2(W.seed, D, 77) % 100 < (isWet(D) ? 60u : 22u); }

// ---------- helpers ----------
static uint8_t u8min(int a, int b) { return (uint8_t)(a < b ? a : b); }
static int imin(int a, int b) { return a < b ? a : b; }
static int imax(int a, int b) { return a > b ? a : b; }

static void entry(World& W, uint8_t kind, uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t flags) {
  if (W.ndiary == DIARY) {
    W.forgot = (uint16_t)imin(65535, W.forgot + 1);
    W.ndiary--;
  }
  memmove(&W.diary[1], &W.diary[0], sizeof(Entry) * W.ndiary);
  W.diary[0] = Entry{W.t, kind, a, b, c, d, flags};
  W.ndiary++;
}

int ownedCount(const World& W) { int c = 0; for (int k = 0; k < NOBJ; k++) if (W.museum[k].n) c++; return c; }
static int nextFree(const World& W, int pool) {
  for (int k = 0; k < NOBJ; k++) if (OBJ_POOL[k] == pool && !W.museum[k].n) return k;
  return -1;
}
static bool keep(World& W, int k, uint8_t src, bool silent) {
  Obj& m = W.museum[k];
  if (m.n) { m.n = u8min(255, m.n + 1); m.touch = W.t; return false; }
  m.n = 1; m.day = (uint16_t)dayOf(W.t); m.src = src; m.touch = W.t;
  if (!silent) entry(W, MUSEUM, (uint8_t)k, 0, 0, 0, 0);
  return true;
}
static void pushAway(World& W, int k) { if (W.nAway < 2) W.away[W.nAway++] = (uint8_t)k; else W.awayMore = 1; }
static int favObject(const World& W) {
  int f = -1;
  for (int k = 0; k < NOBJ; k++) if (W.museum[k].n && (f < 0 || W.museum[k].n > W.museum[f].n)) f = k;
  return f;
}

static void touch(World& W) {
  if (W.t - W.last >= AWAY_MIN) {
    uint8_t days = (uint8_t)imin(255, (int)((W.t - W.last) / 1440));
    entry(W, PULANG, days, W.awayLetters, W.nAway > 0 ? W.away[0] + 1 : 0, W.nAway > 1 ? W.away[1] + 1 : 0,
          W.awayMore ? 8 : 0);
    W.nAway = 0; W.away[0] = W.away[1] = 0; W.awayLetters = 0; W.awayMore = 0;
  }
  W.last = W.t;
}

static void morning(World& W, uint32_t D) {
  bool away = W.t - W.last >= AWAY_MIN;
  int y, m, d;
  dateOf((int32_t)D, &y, &m, &d);
  bool wet = m >= 11 || m <= 5;
  if (wet && isRainy(W, D)) {
    uint16_t season = (uint16_t)(m >= 11 ? y : y - 1);
    if (W.rainSeason != season) {
      W.rainSeason = season;
      bool isNew = keep(W, 18, 3, true);
      if (away) { if (isNew) pushAway(W, 18); }
      else entry(W, MUSIM, 18, 0, 0, 0, 0);
    }
  }
  if (away) {
    if (mix2(W.seed, D, 3) % 2 == 0) { int k = nextFree(W, 5); if (k >= 0) { keep(W, k, 2, true); pushAway(W, k); } }
    if (mix2(W.seed, D, 4) % 3 == 0) W.awayLetters = u8min(9, W.awayLetters + 1);
    return;
  }
  int own[NOBJ], no = 0;
  for (int k = 0; k < NOBJ; k++) if (W.museum[k].n) own[no++] = k;
  if (!no) return;
  int recent = -1;
  for (int i = 0; i < no; i++) if (W.museum[own[i]].day == D - 1) { recent = own[i]; break; }
  if (recent >= 0 || mix2(W.seed, D, 5) % 2 == 0) {
    int k = recent >= 0 ? recent : own[mix2(W.seed, D, 6) % (uint32_t)no];
    uint8_t tpl = W.museum[k].src == 4 ? 4 : (uint8_t)(mix2(W.seed, D, 7) % 4);
    entry(W, MIMPI, (uint8_t)k, tpl, 0, 0, 0);
  }
  if (D % 3 == 0) {
    int ti = 0;
    for (int i = 1; i < 3; i++) if (W.tone[i] > W.tone[ti]) ti = i;
    entry(W, SURAT, (uint8_t)(mix2(W.seed, D, 8) % 4), W.tone[ti] > 0 ? ti + 1 : 0, (uint8_t)(favObject(W) + 1), 0, 1);
  }
}

// ---------- life ----------
void newWorld(World& W, uint32_t seed, uint32_t birth) {
  memset(&W, 0, sizeof(W));
  W.magic = WORLD_MAGIC; W.version = WORLD_VERSION; W.size = sizeof(World);
  W.seed = seed; W.birth = birth; W.t = birth; W.last = birth;
  W.warmth = 3; W.rest = 3;
  for (int i = 0; i < 4; i++) W.ritDay[i] = NONE16;
  W.linkDay = NONE16;
  W.name = (uint8_t)(seed % 16);
  entry(W, PINDAHAN, 0, 0, 0, 0, 0);
}

void advance(World& W, uint32_t now) {
  if (now <= W.t) return;
  uint32_t t0 = W.t;
  int q = (int)(now / 360 - t0 / 360);
  W.warmth = (uint8_t)imax(0, W.warmth - q);
  W.rest = (uint8_t)imax(0, W.rest - q);
  int64_t a = fdiv((int64_t)t0 - 360, 1440) + 1;
  int64_t b = fdiv((int64_t)now - 360, 1440);
  if (b - a + 1 > MAX_CATCHUP_DAYS) a = b - MAX_CATCHUP_DAYS + 1;
  for (int64_t D = a; D <= b; D++) { W.t = (uint32_t)(D * 1440 + 360); morning(W, (uint32_t)D); }
  if (dayOf(now) > dayOf(t0)) { W.moveMin = 0; W.moveFinds = 0; }
  W.t = now;
  if (W.capOn && W.t >= W.capDue) {
    entry(W, KAPSUL, W.capMsg, W.capMade & 255, W.capMade >> 8, 0, 0);
    W.capOn = 0;
  }
}

void poke(World& W, uint32_t now) { advance(W, now); touch(W); }

RitualResult ritual(World& W, uint32_t now, int i) {
  advance(W, now); touch(W);
  uint32_t h = hourOf(W.t);
  if (i == 3 && h >= 5 && h < 19) return {1, -1};
  W.rit[i] = (uint16_t)imin(65535, W.rit[i] + 1);
  if (i == 0) W.warmth = 5;
  if (i == 1) W.rest = u8min(5, W.rest + 2);
  if (i == 2) { W.rest = u8min(5, W.rest + 1); W.warmth = u8min(5, W.warmth + 1); }
  if (i == 3) W.rest = 5;
  uint32_t D = dayOf(W.t);
  int8_t kept = -1;
  if (W.ritDay[i] != D) {
    W.ritDay[i] = (uint16_t)D;
    int k = nextFree(W, i);
    if (k >= 0 && (ownedCount(W) == 0 || mix3(W.seed, D, (uint32_t)i, 9) % 3 != 0)) { keep(W, k, 0, false); kept = (int8_t)k; }
  }
  return {0, kept};
}

int move(World& W, uint32_t now, int minutes, int8_t found[2]) {
  advance(W, now); touch(W);
  minutes = imax(0, imin(255, minutes));
  W.moveMin = (uint16_t)imin(600, W.moveMin + minutes);
  W.moveTotal += (uint32_t)minutes;
  W.rest = u8min(5, W.rest + 1);
  int nf = 0;
  while (W.moveMin >= (W.moveFinds + 1) * 30 && W.moveFinds < 2) {
    W.moveFinds++;
    int k = nextFree(W, 4);
    if (k >= 0) {
      keep(W, k, 1, true);
      entry(W, JALAN, (uint8_t)(W.moveFinds * 30), (uint8_t)k, 0, 0, 0);
      if (found) found[nf] = (int8_t)k;
      nf++;
    }
  }
  return nf;
}

uint8_t giftFor(uint32_t seed, uint32_t D) { return (uint8_t)(19 + mix2(seed, D, 0x51) % 3); }

LinkResult link(World& W, uint32_t now, uint8_t friendName, uint8_t gift) {
  advance(W, now); touch(W);
  uint32_t D = dayOf(W.t);
  if (W.linkDay == D) return {1, -1};
  if (gift >= NOBJ) gift = 19;
  int given = -1;
  for (int k = 0; k < NOBJ; k++)
    if (W.museum[k].n && (given < 0 || W.museum[k].touch > W.museum[given].touch)) given = k;
  keep(W, gift, 4, true);
  entry(W, LINK, gift, friendName & 15, (uint8_t)(given + 1), 0, 0);
  W.linkDay = (uint16_t)D;
  W.linkN = (uint16_t)imin(65535, W.linkN + 1);
  return {0, (int8_t)given};
}

bool openObject(World& W, uint32_t now, int k) {
  advance(W, now); touch(W);
  if (k < 0 || k >= NOBJ || !W.museum[k].n) return false;
  Obj& m = W.museum[k];
  bool dusty = W.t - m.touch > DUST_MIN;
  m.n = u8min(255, m.n + 1); m.touch = W.t;
  return dusty;
}

int firstUnanswered(const World& W) {
  for (int i = 0; i < W.ndiary; i++) if (W.diary[i].kind == SURAT && (W.diary[i].flags & 1)) return i;
  return -1;
}

bool reply(World& W, uint32_t now, int idx, int tone) {
  advance(W, now); touch(W);
  if (idx < 0 || idx >= W.ndiary || tone < 0 || tone > 2) return false;
  Entry& e = W.diary[idx];
  if (e.kind != SURAT || !(e.flags & 1)) return false;
  e.flags = (uint8_t)((e.flags & ~1) | ((tone + 1) << 1));
  W.tone[tone] = (uint16_t)imin(65535, W.tone[tone] + 1);
  return true;
}

bool capsule(World& W, uint32_t now, int msg) {
  advance(W, now); touch(W);
  if (W.capOn) return false;
  W.capOn = 1; W.capMsg = (uint8_t)msg; W.capDue = W.t + CAPSULE_MIN; W.capMade = (uint16_t)relDay(W, W.t);
  return true;
}

static void cap1(char* s) { if (s[0] >= 'a' && s[0] <= 'z') s[0] = (char)(s[0] - 32); }

void ask(World& W, uint32_t now, int i, char* out, size_t n) {
  advance(W, now); touch(W);
  if (i == 0) {
    int f = 0;
    for (int j = 1; j < 4; j++) if (W.rit[j] > W.rit[f]) f = j;
    if (W.rit[f]) snprintf(out, n, "Di tempat aku bisa %s dan ada yang hafal letak gelasnya.", RIT_HOME[f]);
    else snprintf(out, n, "Aku baru pindah. Tanya lagi setelah kita minum teh.");
  } else if (i == 1) {
    int f = favObject(W);
    if (f < 0) snprintf(out, n, "Rakku masih kosong. Ingatanku masih ringan.");
    else { snprintf(out, n, "%s. Sudah %d kali kupegang. %s", OBJ_NAME[f], W.museum[f].n, OBJ_NOTE[f]); cap1(out); }
  } else if (i == 2) {
    char mid[48];
    if (W.forgot) snprintf(mid, sizeof mid, "%u sudah terlepas.", W.forgot);
    else snprintf(mid, sizeof mid, "Belum ada yang terlepas.");
    snprintf(out, n, "Buku harianku cuma muat 12 halaman. %s Tapi benda di rak tidak pernah hilang, dan benda ingat asal-usulnya.", mid);
  } else {
    snprintf(out, n, "Aku tetap minum teh. Kalau kutemukan sesuatu, kusimpan untuk kau lihat waktu pulang.");
  }
}

// ---------- reading ----------
int activity(const World& W) {
  uint32_t h = hourOf(W.t);
  if (h >= 22 || h < 5) return 0;
  if (h < 9) return 1;
  if (h < 12) return 2;
  if (h < 15) return 3;
  if (h < 18) return 4;
  return 5;
}
bool isDusty(const World& W, int k) { return W.museum[k].n && W.t - W.museum[k].touch > DUST_MIN; }
const char* replyText(const Entry& e) { int r = (e.flags >> 1) & 3; return r ? REPLY_TEXT[r - 1] : ""; }

void entryText(const World& W, const Entry& e, char* out, size_t n) {
  (void)W;
  switch (e.kind) {
    case PINDAHAN:
      snprintf(out, n, "Lampunya sudah menyala. Sepatuku masih di depan pintu. Kamar ini mulai terasa seperti rumah.");
      return;
    case MUSEUM: snprintf(out, n, "Kusimpan %s. %s", OBJ_NAME[e.a], OBJ_NOTE[e.a]); return;
    case MIMPI: snprintf(out, n, DREAMS[e.b < 5 ? e.b : 0], OBJ_NAME[e.a]); return;
    case SURAT: {
      char nb[80] = "";
      if (e.c) snprintf(nb, sizeof nb, " NB: %s masih di rak, kemarin kubersihkan.", OBJ_NAME[e.c - 1]);
      snprintf(out, n, "%s%s%s%s", LETTERS[e.a & 3], e.b ? " " : "", e.b ? TONE_LINES[e.b - 1] : "", nb);
      return;
    }
    case PULANG: {
      char finds[96] = "", letters[64] = "";
      if (e.c && e.d && (e.flags & 8)) snprintf(finds, sizeof finds, " Selama itu kutemukan %s, %s dan beberapa benda lain.", OBJ_NAME[e.c - 1], OBJ_NAME[e.d - 1]);
      else if (e.c && e.d) snprintf(finds, sizeof finds, " Selama itu kutemukan %s dan %s.", OBJ_NAME[e.c - 1], OBJ_NAME[e.d - 1]);
      else if (e.c && (e.flags & 8)) snprintf(finds, sizeof finds, " Selama itu kutemukan %s dan beberapa benda lain.", OBJ_NAME[e.c - 1]);
      else if (e.c) snprintf(finds, sizeof finds, " Selama itu kutemukan %s.", OBJ_NAME[e.c - 1]);
      if (e.b) snprintf(letters, sizeof letters, " Ada %d surat di meja, belum sempat kukirim.", e.b);
      snprintf(out, n, "Kamu pergi %d hari.%s%s Sepatumu masih di depan pintu. Duduk dulu.", e.a, finds, letters);
      return;
    }
    case JALAN: snprintf(out, n, "Setelah %d menit berjalan bersama hari ini, kutemukan %s.", e.a, OBJ_NAME[e.b]); return;
    case LINK:
      if (e.c) snprintf(out, n, "%s mampir. Ia meninggalkan %s. Kutitipkan %s untuk kamarnya.", NAMES[e.b & 15], OBJ_NAME[e.a], OBJ_NAME[e.c - 1]);
      else snprintf(out, n, "%s mampir. Ia meninggalkan %s. Aku belum punya apa-apa untuk dititipkan.", NAMES[e.b & 15], OBJ_NAME[e.a]);
      return;
    case MUSIM: snprintf(out, n, "Hujan pertama musim ini. Talang berbunyi sejak subuh. Kusimpan %s di dekat pintu.", OBJ_NAME[e.a]); return;
    case KAPSUL:
      snprintf(out, n, "Surat yang kau titipkan di hari ke-%d sudah sampai: \"%s\" Aku menyimpannya di bawah bantal selama 30 hari.",
               e.b | (e.c << 8), CAPSULE_TEXT[e.a % 3]);
      return;
  }
  if (n) out[0] = 0;
}

uint32_t digest(const World& W) {
  uint32_t h = 0x4b494e31;
  auto put = [&](uint32_t v) { h = mix1(h, v); };
  put(W.seed); put(W.birth); put(W.t); put(W.last); put(W.warmth); put(W.rest);
  for (int i = 0; i < 4; i++) put(W.rit[i]);
  for (int i = 0; i < 4; i++) put(W.ritDay[i]);
  put(W.forgot); put(W.moveMin); put(W.moveFinds); put(W.moveTotal); put(W.linkDay); put(W.linkN);
  for (int i = 0; i < 3; i++) put(W.tone[i]);
  put(W.capOn); put(W.capMsg); put(W.capDue); put(W.capMade);
  put(W.awayLetters); put(W.awayMore); put(W.nAway);
  for (int i = 0; i < W.nAway; i++) put(W.away[i]);
  put(W.rainSeason); put(W.name);
  for (int k = 0; k < NOBJ; k++) { put(W.museum[k].n); put(W.museum[k].day); put(W.museum[k].src); put(W.museum[k].touch); }
  put(W.ndiary);
  for (int i = 0; i < W.ndiary; i++) {
    const Entry& e = W.diary[i];
    put(e.t); put(e.kind); put(e.a); put(e.b); put(e.c); put(e.d); put(e.flags);
  }
  return h;
}

// Same script as TEST_SCRIPT in web/world.js
uint32_t runSelfTest() {
  static const int32_t S[][4] = {
      {0, 1, 0, 0},     {30, 1, 1, 0},    {200, 2, 35, 0},  {400, 3, 3, 20},  {900, 1, 3, 0},   {1600, 4, 0, 0},
      {3000, 1, 2, 0},  {3100, 6, 1, 0},  {4400, 5, 0, 0},  {5000, 1, 0, 0},  {14000, 0, 0, 0}, {14100, 7, 1, 0},
      {20000, 2, 70, 0}, {60000, 0, 0, 0}, {60100, 1, 3, 0}, {61000, 4, 0, 0}};
  const uint32_t birth = minutesFrom(2026, 12, 2, 7, 12);
  static World W;
  newWorld(W, 0x12345678u, birth);
  char buf[200];
  for (auto& s : S) {
    uint32_t now = birth + (uint32_t)s[0];
    switch (s[1]) {
      case 0: poke(W, now); break;
      case 1: ritual(W, now, s[2]); break;
      case 2: move(W, now, s[2], nullptr); break;
      case 3: link(W, now, (uint8_t)s[2], (uint8_t)s[3]); break;
      case 4: openObject(W, now, s[2]); break;
      case 5: { advance(W, now); int i = firstUnanswered(W); if (i >= 0) reply(W, now, i, s[2]); else poke(W, now); break; }
      case 6: capsule(W, now, s[2]); break;
      case 7: ask(W, now, s[2], buf, sizeof buf); break;
    }
  }
  return digest(W);
}

}  // namespace kin
