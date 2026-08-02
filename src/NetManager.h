#pragma once
#include <Arduino.h>
#include <IPAddress.h>

// Owns WiFi lifecycle, mDNS, NTP time sync, and companion-server discovery.
// Named "Net" to avoid clashing with the Arduino core's global `Network`.
//
// WiFi is off by default -- this board's single 2.4GHz radio is shared with
// the Wifi analysis tools (WifiChannelScanner, PacketPulsePage), which need
// to freely call esp_wifi_set_channel(), and ESP-IDF refuses channel
// changes outright while the STA is connected/connecting. So instead of
// staying associated to the home network all the time, NetManager connects
// only when something actually needs it, and drops the connection again as
// soon as nothing does. There are two ways to ask for a connection:
//   - acquire()/release(): a held-open connection for the duration of some
//     activity with a clear start/end (an Assistant session, the OTA
//     Update page). Safe to call from multiple owners; internally just a
//     refcount.
//   - wake(forMs): "connect now if needed and stay up for at least forMs
//     more", for background work that runs on its own schedule and doesn't
//     have a natural release point (WeatherTask's periodic refresh, the
//     initial boot-time location/time/weather fetch, a manual reconnect).
// WiFi drops once every acquire() has a matching release() and every
// wake() deadline has passed.
//
// Attack / promiscuous tools also call parkRadio()/unparkRadio() so a
// background wake() (WeatherTask) cannot reconnect mid-capture and steal
// the channel or make esp_wifi_80211_tx reject frames (en_sys_seq rules).
namespace Net {
void begin();  // one-time init; does NOT connect (see class comment)
void loop();   // drives the connect/idle-disconnect state machine; call periodically

// Held-open connection for an activity with a clear start/end.
void acquire();
void release();

// "Connect now, and keep the connection up for at least forMs from now."
// Extends any existing deadline forward; never shortens it. Safe to call
// repeatedly to keep renewing.
void wake(uint32_t forMs);

// Exclusive radio claim for sniff/deauth tools. Forces STA disconnect and
// blocks reconnect until matching unparkRadio() calls (refcount).
void parkRadio();
void unparkRadio();

bool isConnected();
IPAddress localIp();

// Re-connect using the latest credentials in g_config (called after WIFI
// cmd). Grants a generous wake() window so there's time to verify over
// serial (STATUS, etc.) before it idles back down.
void reconnect();

// Resolve the companion server via mDNS. Returns cached IP if available.
// Empty IPAddress (0.0.0.0) if not yet resolved.
IPAddress serverIp();

// Full base URL, e.g. "http://192.168.1.5:8000". Empty if unresolved.
String serverBaseUrl();

// True once NTP has provided a valid wall-clock time. Sticky across a
// later disconnect -- the system clock keeps ticking on its own once set.
bool timeValid();

// Apply a timezone offset (seconds east of UTC, DST included) so local time is
// displayed. Safe to call repeatedly; only re-syncs when the offset changes.
void setUtcOffset(long offsetSeconds);
}  // namespace Net
