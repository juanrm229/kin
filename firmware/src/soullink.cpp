#include "soullink.h"

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#include "config.h"
#include "hal.h"
#include "storage.h"
#include "ui.h"

namespace soullink {

struct __attribute__((packed)) Packet {
  char magic[4];      // "KIN1"
  uint32_t seed;
  uint8_t name;       // index into NAMES
  uint8_t gift;       // object id the sender gives
  uint16_t day;
  uint8_t tapped;     // 1 once the sender felt its bump
  uint8_t reserved[3];
};
static_assert(sizeof(Packet) == 16, "packet size");

static volatile bool gotPeer = false;
static volatile uint32_t peerTapMs = 0;
static Packet peer;
static uint32_t mySeed = 0;

static void handle(const uint8_t* data, int len, int rssi) {
  if (len != (int)sizeof(Packet)) return;
  Packet p;
  memcpy(&p, data, sizeof p);
  if (memcmp(p.magic, "KIN1", 4) != 0 || p.seed == mySeed || !p.tapped) return;
  if (rssi != 0 && rssi < SOUL_LINK_MIN_RSSI) return;
  if (!gotPeer) peerTapMs = millis();
  peer = p;
  gotPeer = true;
}

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
static void onRecv(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  handle(data, len, info && info->rx_ctrl ? info->rx_ctrl->rssi : 0);
}
#else
static void onRecv(const uint8_t* mac, const uint8_t* data, int len) {
  (void)mac;
  handle(data, len, 0);  // RSSI is not exposed here; the low TX power keeps range short
}
#endif

static void broadcast(const Packet& p) {
  static const uint8_t BC[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  esp_now_send(BC, (const uint8_t*)&p, sizeof p);
}

static bool radioOn() {
  WiFi.mode(WIFI_STA);
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_max_tx_power(SOUL_LINK_TX_QDBM);
  if (esp_now_init() != ESP_OK) return false;
  esp_now_peer_info_t bc = {};
  memset(bc.peer_addr, 0xFF, 6);
  bc.channel = 1;
  bc.encrypt = false;
  esp_now_add_peer(&bc);
  esp_now_register_recv_cb(onRecv);
  return true;
}

static void radioOff() {
  esp_now_unregister_recv_cb();
  esp_now_deinit();
  WiFi.mode(WIFI_OFF);
}

bool run(kin::World& W, char* out, size_t n) {
  uint32_t now = kinNowMinutes();
  kin::advance(W, now);
  if (W.linkDay == kin::dayOf(W.t)) {
    snprintf(out, n, "Sudah ada tamu hari ini. Titipan berikutnya besok.");
    return false;
  }
  ui::drawMessage("Soul Link", "Ketukkan KIN-mu pelan ke KIN lain. Keduanya harus membuka Soul Link. Aku menunggu 20 detik.", false);

  mySeed = W.seed;
  gotPeer = false;
  peerTapMs = 0;
  if (!radioOn()) { radioOff(); snprintf(out, n, "Radioku sedang tidak mau menyala. Coba lagi nanti."); return false; }
  hal::accSetMode(hal::AccMode::Tap);

  Packet me = {};
  memcpy(me.magic, "KIN1", 4);
  me.seed = W.seed;
  me.name = W.name;
  me.gift = kin::giftFor(W.seed, kin::dayOf(W.t));
  me.day = (uint16_t)kin::dayOf(W.t);

  uint32_t start = millis(), myTapMs = 0, lastSend = 0;
  bool paired = false;
  while (millis() - start < SOUL_LINK_WINDOW_MS) {
    if (digitalRead(PIN_ACC_INT) == LOW) {
      uint8_t src = hal::accReadSource();
      if ((src & hal::ACC_SRC_SINGLE_TAP) && !myTapMs) { myTapMs = millis(); me.tapped = 1; }
    }
    // keep telling the other KIN about our tap for a moment, so either order works
    if (myTapMs && millis() - myTapMs < SOUL_LINK_PAIR_MS + 400 && millis() - lastSend > 80) {
      broadcast(me);
      lastSend = millis();
    }
    if (myTapMs && gotPeer) {
      uint32_t a = myTapMs, b = peerTapMs, diff = a > b ? a - b : b - a;
      if (diff <= SOUL_LINK_PAIR_MS) {
        // a few more sends so the friend surely hears us before we go quiet
        for (int i = 0; i < 6; i++) { broadcast(me); delay(60); }
        paired = true;
        break;
      }
      if (millis() - myTapMs > SOUL_LINK_PAIR_MS) { myTapMs = 0; me.tapped = 0; gotPeer = false; }
    }
    if (hal::buttonsPoll() == 'C') break;
    delay(5);
  }
  radioOff();
  hal::accSetMode(hal::AccMode::Activity);

  if (!paired) {
    snprintf(out, n, "Tidak ada yang mengetuk. Mungkin lain kali.");
    return false;
  }
  now = kinNowMinutes();
  uint8_t gift = peer.gift >= 19 && peer.gift <= 21 ? peer.gift : 19;
  kin::LinkResult r = kin::link(W, now, peer.name & 15, gift);
  if (r.code != 0) { snprintf(out, n, "Sudah ada tamu hari ini. Titipan berikutnya besok."); return false; }
  storage::logAction(now, storage::OP_LINK, (uint8_t)((peer.name & 15) | ((gift - 19) << 4)));
  kin::entryText(W, W.diary[0], out, n);
  return true;
}

}  // namespace soullink
