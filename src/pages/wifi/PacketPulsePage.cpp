#include "PacketPulsePage.h"
#include <WiFi.h>
#include <esp_wifi.h>
#include <math.h>
#include <string.h>
#include "../../Display.h"

namespace {
volatile uint32_t g_pktTotal = 0;
volatile uint32_t g_deauthTotal = 0;

// Runs on the WiFi driver task for every captured frame -- keep this cheap.
// Counters are free-running (never reset here) so a lost update from a race
// with the UI task's snapshot-and-diff in hop() just shows up next dwell
// instead of corrupting anything.
void onPromiscuousPacket(void *buf, wifi_promiscuous_pkt_type_t type) {
  g_pktTotal = g_pktTotal + 1;
  if (type != WIFI_PKT_MGMT) return;
  auto *pkt = static_cast<const wifi_promiscuous_pkt_t *>(buf);
  uint8_t subtype = (pkt->payload[0] >> 4) & 0x0F;
  // Frame Control subtype 0xC = Deauthentication, 0xA = Disassociation --
  // both are how a deauth-flood attack kicks clients off a network.
  if (subtype == 0x0C || subtype == 0x0A) g_deauthTotal = g_deauthTotal + 1;
}
}  // namespace

void PacketPulsePage::onEnter() {
  paused_ = false;
  historyCount_ = 0;
  lastDeauthSeenMs_ = 0;
  memset(history_, 0, sizeof(history_));
  memset(deauthAt_, 0, sizeof(deauthAt_));
  lastPktTotal_ = g_pktTotal;
  lastDeauthTotal_ = g_deauthTotal;
  channel_ = MIN_CHANNEL;
  lastHopMs_ = millis();  // first dwell starts now, on MIN_CHANNEL
  lastSampleMs_ = millis();
  esp_wifi_set_promiscuous_rx_cb(&onPromiscuousPacket);
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(channel_, WIFI_SECOND_CHAN_NONE);
}

void PacketPulsePage::onExit() { esp_wifi_set_promiscuous(false); }

void PacketPulsePage::onButton(ButtonId btn) {
  if (btn == BTN_MIDDLE) paused_ = !paused_;
}

void PacketPulsePage::hop() {
  if (paused_) return;
  if (millis() - lastHopMs_ < CHANNEL_HOLD_MS) return;
  lastHopMs_ = millis();

  channel_ = (channel_ >= MAX_CHANNEL) ? MIN_CHANNEL : channel_ + 1;
  // Fails with ESP_ERR_WIFI_STATE if the STA happens to be mid-connect right
  // now (e.g. NetManager waking WiFi for a scheduled weather refresh) --
  // same tolerant retry WifiChannelScanner uses; just try again next dwell.
  esp_wifi_set_channel(channel_, WIFI_SECOND_CHAN_NONE);
}

void PacketPulsePage::sample() {
  if (paused_) return;
  if (millis() - lastSampleMs_ < SAMPLE_MS) return;
  lastSampleMs_ = millis();

  // Snapshot what accumulated since the last sample.
  uint32_t pktNow = g_pktTotal;
  uint32_t deauthNow = g_deauthTotal;
  uint32_t pktDelta = pktNow - lastPktTotal_;
  uint32_t deauthDelta = deauthNow - lastDeauthTotal_;
  lastPktTotal_ = pktNow;
  lastDeauthTotal_ = deauthNow;

  uint16_t pktSample = (uint16_t)min(pktDelta, (uint32_t)0xFFFF);
  bool sawDeauth = deauthDelta > 0;
  if (sawDeauth) lastDeauthSeenMs_ = millis();

  if (historyCount_ < HISTORY_LEN) {
    history_[historyCount_] = pktSample;
    deauthAt_[historyCount_] = sawDeauth;
    historyCount_++;
  } else {
    memmove(history_, history_ + 1, (HISTORY_LEN - 1) * sizeof(history_[0]));
    memmove(deauthAt_, deauthAt_ + 1, (HISTORY_LEN - 1) * sizeof(deauthAt_[0]));
    history_[HISTORY_LEN - 1] = pktSample;
    deauthAt_[HISTORY_LEN - 1] = sawDeauth;
  }
}

void PacketPulsePage::render(U8G2 &gfx) {
  hop();
  sample();
  gfx.clearBuffer();
  gfx.setFont(u8g2_font_5x7_tf);

  bool alerting = lastDeauthSeenMs_ != 0 &&
                  millis() - lastDeauthSeenMs_ < ALERT_HOLD_MS;
  // Blink the alert so it stays eye-catching for its whole hold window
  // instead of just flashing once and fading into the background.
  if (alerting && (millis() / 400) % 2 == 0) {
    gfx.drawStr(0, 7, "** DEAUTH DETECTED **");
  } else {
    gfx.drawStr(0, 7, "PULSE MONITOR");
  }
  char right[10];
  snprintf(right, sizeof(right), "CH%02d", channel_);
  gfx.drawStr(128 - gfx.getStrWidth(right), 7, right);
  if (paused_) gfx.drawStr(58, 7, "||");
  gfx.drawHLine(0, 9, 128);

  constexpr int TOP_Y = 13;
  constexpr int BOTTOM_Y = 58;
  constexpr int CENTER_Y = (TOP_Y + BOTTOM_Y) / 2;
  constexpr int HALF_H = (BOTTOM_Y - TOP_Y) / 2;
  constexpr int AXIS_X = 14;
  constexpr int CHART_W = 128 - AXIS_X;

  if (historyCount_ < 2) {
    gfx.drawStr(20, 34, "Listening...");
    Display::flush();
    return;
  }

  uint16_t maxPkt = 1;  // floor avoids a div-by-zero when the air is quiet
  for (int i = 0; i < historyCount_; i++) maxPkt = max(maxPkt, history_[i]);

  gfx.setFont(u8g2_font_4x6_tr);
  char lbl[6];
  snprintf(lbl, sizeof(lbl), "%u", maxPkt);
  gfx.drawStr(0, TOP_Y + 5, lbl);
  gfx.drawStr(0, CENTER_Y + 2, "0");
  gfx.drawHLine(AXIS_X, CENTER_Y, CHART_W);

  // Audio-waveform style: each sample is a vertical stroke straddling the
  // centerline (mirrored up/down) instead of a connected line trace, scaled
  // against the busiest sample currently on screen. Right-aligned scroll --
  // the most recent sample always lands on the rightmost column, same
  // convention as SignalWaterfallPage's chart.
  for (int x = 0; x < CHART_W; x++) {
    int i = x * (historyCount_ - 1) / max(1, CHART_W - 1);
    int amp = (int)roundf((float)history_[i] / maxPkt * HALF_H);
    int px = AXIS_X + x;
    if (amp > 0) {
      gfx.drawVLine(px, CENTER_Y - amp, 2 * amp + 1);
    } else {
      gfx.drawPixel(px, CENTER_Y);
    }
    // Flag deauth/disassoc columns with a tick above the stroke so a brief
    // spike is still obvious even once it's scrolled mid-chart.
    if (deauthAt_[i]) gfx.drawVLine(px, TOP_Y - 3, 3);
  }

  Display::flush();
}
