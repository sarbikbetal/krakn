#pragma once
#include <Arduino.h>
#include <esp_err.h>
#include <stddef.h>
#include <stdint.h>

// Shared 802.11 management-frame TX helpers for deauth/disassoc injection.
// Requires WslBypass.cpp (ieee80211_raw_frame_sanity_check) and parkRadio()
// so WIFI_IF_STA accepts crafted frames with en_sys_seq=false.
namespace RawTx {

constexpr size_t MGMT_FRAME_LEN = 26;
constexpr uint8_t REASON_PREV_AUTH_INVALID = 0x02;
// Copies of each forged frame per burst variant (deauth/disassoc × direction).
constexpr int BURST_COPIES = 8;

// Fill a 26-byte deauth (subtypeFc=0xC0) or disassoc (0xA0) frame.
void fillMgmtFrame(uint8_t *frame, uint8_t subtypeFc, const uint8_t *dest,
                   const uint8_t *src, const uint8_t *bssid,
                   uint8_t reason = REASON_PREV_AUTH_INVALID);

// Single TX attempt with INVALID_ARG / NO_MEM retries on WIFI_IF_STA.
esp_err_t wifiRawTx(const uint8_t *frame, size_t len = MGMT_FRAME_LEN);

// Transmit `copies` of one forged frame, delaying 1 ms between copies.
// Returns number of successful TX calls (0..copies).
int txCopies(const uint8_t *frame, int copies = BURST_COPIES);

// Marauder/Bruce bidirectional burst: AP->STA and STA->AP, each as deauth
// + disassoc, BURST_COPIES copies per variant (32 frames unicast / 16
// broadcast when all succeed). destMac may be broadcast (FF:..) or a
// unicast client. Returns frames sent.
uint32_t txBidirectionalBurst(const uint8_t *apBssid, const uint8_t *destMac);

}  // namespace RawTx
