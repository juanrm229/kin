#include "serialcmd.h"

#include "config.h"
#include "hal.h"
#include "storage.h"
#include "toolstore.h"

uint32_t kinNowMinutes();
void kinWorldChanged();
void kinClockSet();
void kinRebirth();

using namespace kin;

namespace serialcmd {

static char line[360];
static uint16_t len = 0;
static uint32_t lastCmdMs = 0;

bool recentlyActive() { return lastCmdMs && millis() - lastCmdMs < USB_IDLE_SLEEP_MS; }

static void printJournal(const World& W) {
  char buf[360];
  Serial.printf("KIN %s / catatan kamar\n\n", NAMES[W.name]);
  for (int i = W.ndiary - 1; i >= 0; i--) {
    const Entry& e = W.diary[i];
    Serial.printf("Hari ke-%lu - %s\n", (unsigned long)relDay(W, e.t), KIND_NAME[e.kind]);
    entryText(W, e, buf, sizeof buf);
    if (replyText(e)[0]) Serial.printf("%s (Balasanmu: %s)\n\n", buf, replyText(e));
    else Serial.printf("%s\n\n", buf);
  }
  if (W.forgot) Serial.printf("%u catatan lama sudah terlepas. Bendanya masih di museum.\n", W.forgot);
  Serial.println("END");
}

static void printInfo(const World& W) {
  uint32_t now = kinNowMinutes();
  int y, m, d;
  dateOf((int32_t)(now / 1440), &y, &m, &d);
  uint16_t mv = hal::batteryMv();
  Serial.printf(
      "{\"fw\":\"%s\",\"edition\":\"%s\",\"name\":\"%s\",\"seed\":%lu,\"day\":%lu,\"t\":%lu,\"time\":\"%04d-%02d-%02d %02lu:%02lu\","
      "\"bat\":%u,\"pct\":%u,\"museum\":%d,\"diary\":%d,\"forgot\":%u,\"log\":%lu,\"rtc\":%s,\"acc\":%s}\n",
      KIN_FW_VERSION, KIN_EDITION, NAMES[W.name], (unsigned long)W.seed, (unsigned long)relDay(W, now), (unsigned long)now, y, m, d,
      (unsigned long)((now % 1440) / 60), (unsigned long)(now % 60), mv, hal::batteryPercent(mv), ownedCount(W), W.ndiary,
      W.forgot, (unsigned long)storage::logCount(), hal::rtcPresent() ? "true" : "false",
      hal::accPresent() ? "true" : "false");
}

static bool run(World& W, char* cmd) {
  if (!strcmp(cmd, "HELP")) {
    Serial.println("HELP | INFO | TIME YYYY-MM-DDTHH:MM:SS | EXPORT | DUMP | SELFTEST | RESET YA");
    toolstore::help(Serial);
    return false;
  }
  if (!strcmp(cmd, "INFO")) { printInfo(W); return false; }
  if (!strcmp(cmd, "EXPORT")) { printJournal(W); return false; }
  if (!strcmp(cmd, "DUMP")) {
    Serial.printf("SEED %lu\nBIRTH %lu\nNAME %s\n", (unsigned long)W.seed, (unsigned long)W.birth, NAMES[W.name]);
    storage::dumpLog(Serial);
    Serial.println("END");
    return false;
  }
  if (!strcmp(cmd, "SELFTEST")) {
    uint32_t got = runSelfTest();
    Serial.printf("SELFTEST %lu %s (acuan %lu)\n", (unsigned long)got, got == SELFTEST_DIGEST ? "OK" : "GAGAL",
                  (unsigned long)SELFTEST_DIGEST);
    return false;
  }
  if (!strncmp(cmd, "TIME ", 5)) {
    int y, mo, d, h, mi, s = 0;
    if (sscanf(cmd + 5, "%d-%d-%dT%d:%d:%d", &y, &mo, &d, &h, &mi, &s) < 5 || y < 2026 || mo < 1 || mo > 12 ||
        d < 1 || d > 31 || h > 23 || mi > 59) {
      Serial.println("ERR format: TIME 2026-12-02T14:05:00");
      return false;
    }
    uint32_t sec = minutesFrom(y, mo, d, h, mi) * 60u + (uint32_t)s;
    if (!hal::rtcWrite(sec)) { Serial.println("ERR jam tidak menjawab"); return false; }
    kinClockSet();
    if (sec / 60 < W.t) Serial.println("OK jam disetel. Dunia KIN tidak mundur; ia menunggu sampai jam menyusul.");
    else Serial.println("OK jam disetel");
    return true;
  }
  if (!strcmp(cmd, "RESET YA")) {
    kinRebirth();
    Serial.println("OK KIN baru lahir");
    return true;
  }
  if (!strcmp(cmd, "RESET")) { Serial.println("Ketik RESET YA untuk menghapus seluruh hidup KIN ini."); return false; }
  bool redraw = false;
  if (toolstore::command(cmd, kinNowMinutes(), &redraw)) return redraw;
  Serial.println("ERR perintah tidak dikenal. Ketik HELP.");
  return false;
}

bool poll(World& W) {
  bool redraw = false;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      line[len] = 0;
      if (len) {
        lastCmdMs = millis();
        toolstore::pressed(kinNowMinutes());  // Meja KIN talking means the owner is here
        redraw |= run(W, line);
      }
      len = 0;
    } else if (len < sizeof(line) - 1) {
      line[len++] = c;
    }
  }
  return redraw;
}

}  // namespace serialcmd
