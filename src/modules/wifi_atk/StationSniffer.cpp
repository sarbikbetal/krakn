#include "StationSniffer.h"
#include <WiFi.h>
#include <esp_wifi.h>
#include <string.h>
#include "../../Log.h"
#include "../../NetManager.h"

namespace {
constexpr size_t RING_SIZE = 32;
// Ignore one-off MAC sightings (air noise / mis-tagged frames).
constexpr uint32_t MIN_FRAMES_TO_LIST = 2;

struct StaRingEntry {
  uint8_t mac[6];
  int8_t rssi;
};

StaRingEntry g_staRing[RING_SIZE];
volatile uint32_t g_staHead = 0;
volatile uint32_t g_staTail = 0;
uint8_t g_staBssid[6] = {0};
StationSniffer *g_staActive = nullptr;

bool isBroadcastOrZero(const uint8_t *mac) {
  bool allFf = true, allZero = true;
  for (int i = 0; i < 6; i++) {
    if (mac[i] != 0xFF) allFf = false;
    if (mac[i] != 0x00) allZero = false;
  }
  return allFf || allZero;
}

bool macEq(const uint8_t *a, const uint8_t *b) {
  return memcmp(a, b, 6) == 0;
}

// Multicast / group addresses are not unicast STAs (I/G bit in first octet).
bool isUnicastStaMac(const uint8_t *mac) {
  if (isBroadcastOrZero(mac) || macEq(mac, g_staBssid)) return false;
  if (mac[0] & 0x01) return false;
  return true;
}

void pushSta(const uint8_t *mac, int8_t rssi) {
  if (!isUnicastStaMac(mac)) return;
  uint32_t next = (g_staHead + 1) % RING_SIZE;
  if (next == g_staTail) return;  // full -- drop
  memcpy(g_staRing[g_staHead].mac, mac, 6);
  g_staRing[g_staHead].rssi = rssi;
  g_staHead = next;
}

// Only frames that imply association (or an association handshake) with the
// target BSSID. Probe req/resp and loose "mentions BSSID" mgmt were pulling
// in every phone that scanned the channel.
void onStaFrame(void *buf, wifi_promiscuous_pkt_type_t type) {
  if (!g_staActive) return;
  auto *pkt = static_cast<const wifi_promiscuous_pkt_t *>(buf);
  const uint8_t *fc = pkt->payload;
  uint16_t len = pkt->rx_ctrl.sig_len;
  if (len < 24) return;
  int8_t rssi = pkt->rx_ctrl.rssi;

  uint8_t frameType = (fc[0] >> 2) & 0x03;
  uint8_t subtype = (fc[0] >> 4) & 0x0F;
  const uint8_t *addr1 = fc + 4;
  const uint8_t *addr2 = fc + 10;

  if (type == WIFI_PKT_DATA || frameType == 2) {
    bool toDs = fc[1] & 0x01;
    bool fromDs = fc[1] & 0x02;
    // Infrastructure data with our AP as BSSID:
    //   ToDS:   Addr1=BSSID, Addr2=STA  (client uplink)
    //   FromDS: Addr2=BSSID, Addr1=STA  (client downlink)
    // Do not use Addr3 (FromDS SA is often a wired/LAN host, not a WiFi STA).
    if (toDs && !fromDs && macEq(addr1, g_staBssid)) {
      pushSta(addr2, rssi);
    } else if (fromDs && !toDs && macEq(addr2, g_staBssid)) {
      pushSta(addr1, rssi);
    }
    // WDS (toDs&&fromDs) skipped -- mesh/repeater MACs are not clients.
  } else if (type == WIFI_PKT_MGMT || frameType == 0) {
    // Assoc / Reassoc only (not probe/beacon/auth spam from the neighborhood).
    // 0x0 = Assoc Req  (DA=AP, SA=STA)
    // 0x1 = Assoc Resp (DA=STA, SA=AP)
    // 0x2 = Reassoc Req
    // 0x3 = Reassoc Resp
    switch (subtype) {
      case 0x0:
      case 0x2:
        if (macEq(addr1, g_staBssid)) pushSta(addr2, rssi);
        break;
      case 0x1:
      case 0x3:
        if (macEq(addr2, g_staBssid)) pushSta(addr1, rssi);
        break;
      default:
        break;
    }
  }
}
}  // namespace

void StationSniffer::begin(const uint8_t *bssid, const char *ssid,
                           uint8_t channel) {
  end();
  memcpy(bssid_, bssid, 6);
  memcpy(g_staBssid, bssid, 6);
  strlcpy(ssid_, ssid && ssid[0] ? ssid : "hidden", sizeof(ssid_));
  channel_ = channel < 1 ? 1 : (channel > 14 ? 14 : channel);
  count_ = 0;
  framesSeen_ = 0;
  g_staHead = 0;
  g_staTail = 0;
  memset(clients_, 0, sizeof(clients_));
  active_ = true;
  g_staActive = this;

  Net::parkRadio();
  wifi_promiscuous_filter_t filt = {};
  filt.filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT | WIFI_PROMIS_FILTER_MASK_DATA;
  esp_wifi_set_promiscuous_filter(&filt);
  esp_wifi_set_promiscuous_rx_cb(&onStaFrame);
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(channel_, WIFI_SECOND_CHAN_NONE);
  Log::info("StationSniffer: watch '%s' CH%02d", ssid_, channel_);
}

void StationSniffer::end() {
  if (!active_ && g_staActive != this) return;
  esp_wifi_set_promiscuous(false);
  if (g_staActive == this) {
    g_staActive = nullptr;
    if (active_) Net::unparkRadio();
  }
  active_ = false;
}

void StationSniffer::consider(const uint8_t *mac, int8_t rssi) {
  framesSeen_++;
  for (int i = 0; i < count_; i++) {
    if (macEq(clients_[i].mac, mac)) {
      clients_[i].rssi = rssi;
      clients_[i].lastSeenMs = millis();
      clients_[i].frames++;
      // Promote to front once it crosses the list threshold so the UI
      // surfaces confirmed STAs first.
      if (clients_[i].frames == MIN_FRAMES_TO_LIST && i > 0) {
        Client tmp = clients_[i];
        for (int j = i; j > 0; j--) clients_[j] = clients_[j - 1];
        clients_[0] = tmp;
      }
      return;
    }
  }
  if (count_ < MAX_CLIENTS) {
    for (int i = count_; i > 0; i--) clients_[i] = clients_[i - 1];
    count_++;
  } else {
    for (int i = MAX_CLIENTS - 1; i > 0; i--) clients_[i] = clients_[i - 1];
  }
  memcpy(clients_[0].mac, mac, 6);
  clients_[0].rssi = rssi;
  clients_[0].lastSeenMs = millis();
  clients_[0].frames = 1;
}

int StationSniffer::listedCount() const {
  int n = 0;
  for (int i = 0; i < count_; i++) {
    if (clients_[i].frames >= MIN_FRAMES_TO_LIST) n++;
  }
  return n;
}

const StationSniffer::Client *StationSniffer::listedAt(int listedIndex) const {
  int seen = 0;
  for (int i = 0; i < count_; i++) {
    if (clients_[i].frames < MIN_FRAMES_TO_LIST) continue;
    if (seen == listedIndex) return &clients_[i];
    seen++;
  }
  return nullptr;
}

void StationSniffer::tick() {
  if (!active_) return;
  while (g_staTail != g_staHead) {
    StaRingEntry &e = g_staRing[g_staTail];
    consider(e.mac, e.rssi);
    g_staTail = (g_staTail + 1) % RING_SIZE;
  }
}
