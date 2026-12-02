#include "storage.h"

#include <LittleFS.h>

namespace storage {

static const char* STATE = "/world.bin";
static const char* STATE_TMP = "/world.tmp";
static const char* LOG = "/log.bin";

static uint32_t crc32(const uint8_t* p, size_t n) {
  uint32_t c = 0xFFFFFFFF;
  while (n--) {
    c ^= *p++;
    for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320 & (0u - (c & 1)));
  }
  return ~c;
}
static uint16_t crc16(const uint8_t* p, size_t n) {
  uint16_t c = 0xFFFF;
  while (n--) {
    c ^= (uint16_t)(*p++) << 8;
    for (int k = 0; k < 8; k++) c = (c & 0x8000) ? (uint16_t)((c << 1) ^ 0x1021) : (uint16_t)(c << 1);
  }
  return c;
}

bool begin() { return LittleFS.begin(true); }

bool loadWorld(kin::World& W) {
  File f = LittleFS.open(STATE, "r");
  if (!f) return false;
  uint32_t crc = 0;
  bool ok = f.read((uint8_t*)&W, sizeof(W)) == sizeof(W) && f.read((uint8_t*)&crc, 4) == 4;
  f.close();
  return ok && W.magic == kin::WORLD_MAGIC && W.version == kin::WORLD_VERSION && W.size == sizeof(W) &&
         crc == crc32((const uint8_t*)&W, sizeof(W));
}

bool saveWorld(const kin::World& W) {
  // write to a temp file first so a power cut never leaves a half-written world
  File f = LittleFS.open(STATE_TMP, "w");
  if (!f) return false;
  uint32_t crc = crc32((const uint8_t*)&W, sizeof(W));
  bool ok = f.write((const uint8_t*)&W, sizeof(W)) == sizeof(W) && f.write((const uint8_t*)&crc, 4) == 4;
  f.close();
  if (!ok) return false;
  LittleFS.remove(STATE);
  return LittleFS.rename(STATE_TMP, STATE);
}

void logAction(uint32_t t, uint8_t op, uint8_t arg) {
  uint8_t r[8];
  memcpy(r, &t, 4);
  r[4] = op;
  r[5] = arg;
  uint16_t c = crc16(r, 6);
  memcpy(r + 6, &c, 2);
  File f = LittleFS.open(LOG, "a");
  if (!f) return;
  f.write(r, 8);
  f.close();
}

uint32_t logCount() {
  File f = LittleFS.open(LOG, "r");
  if (!f) return 0;
  uint32_t n = f.size() / 8;
  f.close();
  return n;
}

void dumpLog(Print& out) {
  File f = LittleFS.open(LOG, "r");
  if (!f) return;
  uint8_t r[8];
  char hex[17];
  while (f.read(r, 8) == 8) {
    for (int i = 0; i < 8; i++) sprintf(hex + i * 2, "%02x", r[i]);
    out.print("LOG ");
    out.println(hex);
  }
  f.close();
}

void wipe() {
  LittleFS.remove(STATE);
  LittleFS.remove(STATE_TMP);
  LittleFS.remove(LOG);
}

}  // namespace storage
