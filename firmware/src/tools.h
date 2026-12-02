// KIN Saku tools: time (prayer times, Hijri date, Javanese pasaran), QR codes,
// a reading tracker, Lingkar (small daily acts of connection and meaning) and lost mode.
// A straight port of web/tools.js. This file and tools.cpp have no Arduino dependency,
// so the native tests can check them against the JavaScript reference.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace tools {

constexpr int MAX_BOOKS = 6, MAX_PEOPLE = 12, MAX_FRIENDS = 16, MAX_DATES = 4, MAX_ROWS = 60, LOG_DAYS = 14, MAX_TRAIL = 8;
constexpr int QR_MAX_VERSION = 10, QR_MAX_SIZE = 17 + 4 * QR_MAX_VERSION, QR_MAX_TEXT = 270;
constexpr uint32_t TOOLS_MAGIC = 0x4b544f4c;  // "KTOL"
constexpr uint16_t TOOLS_VERSION = 1;

enum Face : uint8_t { FACE_ROOM = 0, FACE_CARD = 1, FACE_QRIS = 2, FACE_TIME = 3 };
enum Row : uint8_t { ROW_SAPA = 0, ROW_TEMU = 1, ROW_MAKNA = 2, ROW_BACA = 3 };

struct Book { char title[29]; uint16_t total, page; int32_t start, done; };
struct Person { char name[17]; int32_t last; uint16_t n; };
struct Friend { char name[17]; char handle[21]; char reading[25]; int32_t day; };
struct DateMark { char label[21]; int32_t day; uint8_t yearly; };

struct State {
  uint32_t magic;
  uint16_t version, size;
  uint8_t face;
  char name[24], tag[32], wa[20], ig[24], msg[96], key[9];
  uint8_t lostHours;
  char qrCard[121], qrQris[QR_MAX_TEXT + 1];
  char city[17];
  double lat, lon;
  int8_t tz, hijriAdj;
  Book books[MAX_BOOKS];
  uint8_t nbooks;
  int32_t logDay;
  uint16_t log[LOG_DAYS];
  uint16_t finished;
  Person people[MAX_PEOPLE];
  uint8_t npeople;
  DateMark dates[MAX_DATES];
  uint8_t ndates;
  Friend friends[MAX_FRIENDS];
  uint8_t nfriends;
  uint8_t rows[MAX_ROWS];
  uint8_t nrows;
  uint16_t counts[4];
  int32_t sapaDay;
  uint8_t sapaSkip;
  int32_t maknaDay;
  uint16_t makna[3];
  uint8_t lost;
  uint32_t lostSince;
  char entered[9];
  uint32_t trail[MAX_TRAIL];
  uint8_t ntrail;
  uint32_t lastPress;
};

void newTools(State& T);

// ---------- calendar ----------
extern const char* const DAY_NAMES[7];
extern const char* const PASARAN[5];
extern const char* const MONTHS[12];
extern const char* const HIJRI_MONTHS[12];
int weekday(int32_t D);
int pasaran(int32_t D);
void hijri(int32_t D, int adj, int* y, int* m, int* d);
void dateText(int32_t D, char* out, size_t n);
void hijriText(int32_t D, int adj, char* out, size_t n);

// ---------- prayer times (minutes after local midnight) ----------
extern const char* const PRAYER_NAMES[7];
void prayerTimes(int32_t D, double lat, double lon, int tz, int out[7]);
void hhmm(int minutes, char* out, size_t n);
// next prayer (skips Imsak and Terbit) from minute-of-day m: returns index, writes minutes until
int nextPrayer(const int times[7], int m, int* left);

// ---------- QR codes ----------
struct Qr {
  uint8_t size, version, mask;
  char ecc;
  uint8_t mods[QR_MAX_SIZE * QR_MAX_SIZE];  // 1 = dark, row by row
};
bool qrEncode(const char* text, Qr& out);
void waLink(const char* number, const char* text, char* out, size_t n);
void lostQrText(const State& T, char* out, size_t n);
void cardQrText(const State& T, char* out, size_t n);  // chosen link, else a plain WA/IG link

// ---------- reading ----------
bool addBook(State& T, const char* title, int total);
int readPages(State& T, int32_t D, int i, int n);  // 1 = finished it, 0 = not yet, -1 = no such book
bool readingToday(const State& T, int32_t D);
void logWindow(const State& T, int32_t D, uint16_t out[LOG_DAYS]);  // oldest first, today last
int streak(const State& T, int32_t D);
int pace(const State& T, int32_t D);
const Book* currentBook(const State& T);

// ---------- Lingkar ----------
extern const char* const SAPA_WEAK[6];
extern const char* const SAPA_FRIEND[8];
extern const char* const MAKNA_Q[7];
extern const char* const MAKNA_A[3];
extern const char* const MAKNA_SAY[3];
extern const char* const KAGUM[5];
extern const char* const SAPA_SAY[3];
int sapaPick(const State& T, int32_t D, uint32_t seed, char* out, size_t n);  // returns person index or -1
bool sapaDone(State& T, int32_t D, int who);
int daysSince(const Person& p, int32_t D);  // -1 = never
const char* maknaQuestion(int32_t D, uint32_t seed);
bool maknaAnswer(State& T, int32_t D, int a);
const char* kagumText(int32_t D, uint32_t seed);
bool addFriend(State& T, const char* name, const char* handle, const char* reading, int32_t D);  // true if new

// ---------- important dates ----------
bool nextDate(const State& T, int32_t D, const char** label, int* days);

// ---------- lost mode ----------
bool hasContact(const State& T);
bool checkLost(State& T, uint32_t now);
void setLost(State& T, uint32_t now, bool on);
int lostPress(State& T, char btn);  // 1 = opened, -1 = wrong code, 0 = keep typing
void lostMoved(State& T, uint32_t now);

// copy keeping only printable ASCII
void copyAscii(char* dst, size_t n, const char* src);

}  // namespace tools
