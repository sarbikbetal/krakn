#pragma once
#include <Arduino.h>
#include "PcapStore.h"
#include "../../WifiChannelScanner.h"

// Capture engine for the Brucegotchi attack page: channel-hops looking for
// APs (RECON), sends a capped deauth burst at a chosen target to force a
// reassociation (INTERACT), then lingers listening for the resulting EAPOL
// 4-way handshake (WAIT). Hopping mode scores targets (Airtel_ prefix,
// then RSSI, then PSK vs SAE) and stays on one AP for MIN_PASSES_HOPPING
// cycles before moving on. Locked (beginTargeted) skips hopping, starts in
// INTERACT, and uses a higher burst cap that resets after WAIT timeout.
// Lifecycle mirrors WifiChannelScanner: begin() on enter, tick() once per
// render(), end() on exit -- exactly one instance ever drives the radio at
// a time (this board's single 2.4GHz radio, same assumption
// WifiChannelScanner.h documents).
//
// Captured frames (a target's beacon plus every distinct EAPOL message seen
// for it) are written to a PcapStore per target as they arrive, using
// whichever backend begin() was given -- SD if a card was detected, else a
// PSRAM buffer that stays resident after end() so LootServer can serve it.
class HandshakeSniffer {
 public:
  enum Phase { RECON, INTERACT, WAIT };

  static constexpr int MAX_TARGETS = 16;
  static constexpr uint8_t MIN_CHANNEL = 1;
  static constexpr uint8_t MAX_CHANNEL = 14;
  // Hopping (Pwnagotchi page): cap per AP so one BSSID cannot monopolize
  // the radio. Locked (Scanner → Brucegotchi): higher cap; WAIT already
  // gives clients time to reauth, and the counter resets after timeout.
  static constexpr int MAX_DEAUTHS_PER_TARGET = 6;
  static constexpr int MAX_DEAUTHS_LOCKED = 32;
  // Hopping: complete this many full INTERACT→WAIT cycles on one AP
  // before pickTarget() will move to the next scored candidate.
  static constexpr int MIN_PASSES_HOPPING = 4;

  struct Target {
    uint8_t bssid[6] = {0};
    char ssid[33] = {0};
    uint8_t channel = 0;
    int8_t rssi = -127;
    uint32_t lastSeenMs = 0;
    ApSecurity security = SEC_OPEN;
    bool psk = false;
    bool sae = false;
    bool enterprise = false;
    int cyclePasses = 0;

    // Most recent raw beacon frame for this BSSID, written into the pcap
    // ahead of the first EAPOL frame so tools that expect a beacon (to
    // auto-populate the SSID) still see one. Prefer a real Beacon (subtype
    // 0x08) over Probe Response when both are seen.
    static constexpr size_t BEACON_CAP = 512;
    uint8_t beacon[BEACON_CAP] = {0};
    uint16_t beaconLen = 0;
    bool beaconIsReal = false;

    uint8_t eapolSeenMask = 0;  // bit i => EAPOL message (i+1) seen
    bool handshakeCaptured = false;
    bool loggedToStore = false;

    int deauthsSent = 0;
    uint32_t lastDeauthMs = 0;

    PcapStore store;
  };

  void begin(PcapStore::Backend backend);
  // Same as begin(), but locks onto one AP: no channel hop, only that
  // BSSID is ever INTERACTed with. Starts in INTERACT immediately. After a
  // WAIT timeout the deauth cap is reset so hunting continues.
  // Optional staMac makes deauth unicast to that client (nullptr = broadcast).
  void beginTargeted(PcapStore::Backend backend, const uint8_t *bssid,
                     const char *ssid, uint8_t channel, int8_t rssi = -127,
                     const uint8_t *staMac = nullptr);
  void end();
  void tick();

  // Drop every target's PcapStore (frees PSRAM). Call when the page exits
  // so leftover loot doesn't keep the session budget reserved forever.
  void releaseLoot();

  void setDeauthEnabled(bool on);
  bool deauthEnabled() const { return deauthEnabled_; }
  bool locked() const { return locked_; }

  // Unicast deauth destination (client MAC). clearDeauthDest() restores
  // broadcast. Ignored when deauth is disabled.
  void setDeauthDest(const uint8_t *staMac);
  void clearDeauthDest();
  bool deauthDestSet() const { return deauthDestSet_; }
  const uint8_t *deauthDest() const { return deauthDest_; }

  Phase phase() const { return phase_; }
  uint8_t currentChannel() const { return channel_; }

  int targetCount() const { return targetCount_; }
  const Target &targetAt(int i) const { return targets_[i]; }
  int activeTargetIndex() const { return activeTarget_; }

  int handshakeCount() const { return handshakeCount_; }
  // Targets that still have a pcap on this sniffer (PSRAM buffer or SD
  // bytes). Differs from handshakeCount() if a slot was never persisted.
  int lootCount() const;
  uint32_t framesSeen() const { return framesSeen_; }
  uint32_t deauthsSent() const { return deauthsSentTotal_; }

  // Latest status lines for the OLED (newest last). Same events as serial.
  static constexpr int STATUS_LINES = 2;
  static constexpr int STATUS_LEN = 32;
  int statusLineCount() const { return statusCount_; }
  const char *statusLine(int i) const {
    if (i < 0 || i >= statusCount_) return "";
    return status_[i];
  }

 private:
  void clearTargets();
  void resetSlot(int i);
  // Log to Serial and push a truncated copy onto the OLED status ring.
  void note(const char *fmt, ...) __attribute__((format(printf, 2, 3)));

  void hop();
  void drainQueue();
  void handleBeacon(const uint8_t *buf, uint16_t len, uint8_t channel,
                     int8_t rssi, bool isRealBeacon);
  void handleEapol(const uint8_t *buf, uint16_t len, uint8_t channel,
                    int8_t rssi);
  int findOrAddTarget(const uint8_t *bssid);
  int evictFor(const uint8_t *bssid, int candScore);
  int scoreTarget(const Target &t) const;
  void pickTarget();
  void sendDeauth(Target &t);
  bool persistFrame(Target &t, const uint8_t *buf, uint16_t len);
  static bool slotHasLoot(const Target &t);

  Target targets_[MAX_TARGETS];
  int targetCount_ = 0;
  int activeTarget_ = -1;

  Phase phase_ = RECON;
  uint8_t channel_ = MIN_CHANNEL;
  uint32_t phaseStartMs_ = 0;
  uint32_t lastHopMs_ = 0;
  bool initialSweepDone_ = false;

  bool deauthEnabled_ = true;
  bool locked_ = false;
  uint8_t lockedBssid_[6] = {0};
  uint8_t deauthDest_[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  bool deauthDestSet_ = false;
  PcapStore::Backend backend_ = PcapStore::BACKEND_NONE;

  int handshakeCount_ = 0;
  uint32_t framesSeen_ = 0;
  uint32_t deauthsSentTotal_ = 0;

  char status_[STATUS_LINES][STATUS_LEN] = {};
  int statusCount_ = 0;
};
