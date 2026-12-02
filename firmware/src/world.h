// KIN world engine v1 (C++ port).
// Must stay identical to the reference in web/world.js. SELFTEST checks this.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace kin {

constexpr int NOBJ = 22;
constexpr int DIARY = 12;
constexpr uint16_t NONE16 = 65535;
constexpr uint32_t WORLD_MAGIC = 0x4B494E31;  // "KIN1"
constexpr uint16_t WORLD_VERSION = 1;

enum Kind : uint8_t { PINDAHAN, MUSEUM, MIMPI, SURAT, PULANG, JALAN, LINK, MUSIM, KAPSUL };

struct Obj {
  uint8_t n;      // times held, 0 = not owned
  uint8_t src;    // 0 ritual, 1 jalan bersama, 2 temuan, 3 musim, 4 titipan
  uint16_t day;   // absolute day it arrived
  uint32_t touch; // minute last held
};

struct Entry {
  uint32_t t;
  uint8_t kind, a, b, c, d, flags;  // flags: bit0 needs reply, bit1-2 reply tone, bit3 more finds
};

struct World {
  uint32_t magic;
  uint16_t version, size;
  uint32_t seed, birth, t, last;
  uint8_t warmth, rest;
  uint16_t rit[4], ritDay[4];
  Obj museum[NOBJ];
  Entry diary[DIARY];  // index 0 = newest
  uint8_t ndiary;
  uint16_t forgot;
  uint16_t moveMin;
  uint8_t moveFinds;
  uint32_t moveTotal;
  uint16_t linkDay, linkN;
  uint16_t tone[3];
  uint8_t capOn, capMsg;
  uint32_t capDue;
  uint16_t capMade;
  uint8_t away[2], nAway, awayLetters, awayMore;
  uint16_t rainSeason;
  uint8_t name;
};

struct RitualResult { uint8_t code; int8_t kept; };
struct LinkResult { uint8_t code; int8_t given; };

// tables
extern const char* const OBJ_NAME[NOBJ];
extern const char* const OBJ_NOTE[NOBJ];
extern const uint8_t OBJ_POOL[NOBJ];
extern const char* const SRC_NAME[5];
extern const char* const NAMES[16];
extern const char* const KIND_NAME[9];
extern const char* const RITUAL_NAME[4];
extern const char* const RITUAL_SAY[4];
extern const char* const NOT_SLEEPY;
extern const char* const REPLY_TEXT[3];
extern const char* const CAPSULE_TEXT[3];
extern const char* const QUESTION[4];
extern const char* const ACTIVITY[6];

// math
uint32_t mix(uint32_t seed, const uint32_t* xs, int n);
uint32_t mix1(uint32_t seed, uint32_t a);
uint32_t mix2(uint32_t seed, uint32_t a, uint32_t b);
uint32_t mix3(uint32_t seed, uint32_t a, uint32_t b, uint32_t c);
inline uint32_t dayOf(uint32_t t) { return t / 1440; }
inline uint32_t hourOf(uint32_t t) { return (t % 1440) / 60; }
void dateOf(int32_t D, int* y, int* m, int* d);
uint32_t minutesFrom(int y, int mo, int d, int h, int mi);
bool isRainy(const World& W, uint32_t D);

// life
void newWorld(World& W, uint32_t seed, uint32_t birth);
void advance(World& W, uint32_t now);
void poke(World& W, uint32_t now);
RitualResult ritual(World& W, uint32_t now, int i);
int move(World& W, uint32_t now, int minutes, int8_t found[2]);
uint8_t giftFor(uint32_t seed, uint32_t D);
LinkResult link(World& W, uint32_t now, uint8_t friendName, uint8_t gift);
bool openObject(World& W, uint32_t now, int k);
int firstUnanswered(const World& W);
bool reply(World& W, uint32_t now, int idx, int tone);
bool capsule(World& W, uint32_t now, int msg);
void ask(World& W, uint32_t now, int i, char* out, size_t n);

// reading
int ownedCount(const World& W);
int activity(const World& W);
bool isDusty(const World& W, int k);
inline uint32_t relDay(const World& W, uint32_t t) { return dayOf(t) - dayOf(W.birth) + 1; }
void entryText(const World& W, const Entry& e, char* out, size_t n);
const char* replyText(const Entry& e);
uint32_t digest(const World& W);

// determinism self-test: returns digest of the shared script
uint32_t runSelfTest();
constexpr uint32_t SELFTEST_DIGEST = 1880201507u;  // from tests/vectors.json

}  // namespace kin
