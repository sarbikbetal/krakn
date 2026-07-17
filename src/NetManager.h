#pragma once
#include <Arduino.h>
#include <IPAddress.h>

// Owns WiFi lifecycle, mDNS, NTP time sync, and companion-server discovery.
// Named "Net" to avoid clashing with the Arduino core's global `Network`.
namespace Net {
void begin();       // start mDNS responder (deskmate.local) once
void loop();        // maintain connection; call periodically from a task
bool isConnected();
IPAddress localIp();

// Re-connect using the latest credentials in g_config (called after WIFI cmd).
void reconnect();

// Resolve the companion server via mDNS. Returns cached IP if available.
// Empty IPAddress (0.0.0.0) if not yet resolved.
IPAddress serverIp();

// Full base URL, e.g. "http://192.168.1.5:8000". Empty if unresolved.
String serverBaseUrl();

// True once NTP has provided a valid wall-clock time.
bool timeValid();

// Apply a timezone offset (seconds east of UTC, DST included) so local time is
// displayed. Safe to call repeatedly; only re-syncs when the offset changes.
void setUtcOffset(long offsetSeconds);
}  // namespace Net
