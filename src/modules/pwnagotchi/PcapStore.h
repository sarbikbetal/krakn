#pragma once
#include <Arduino.h>
#include <FS.h>

// Standard libpcap writer for one target's captured frames (beacon + EAPOL
// 1-4), backed by either the SD card or a PSRAM buffer -- whichever backend
// HandshakeSniffer::begin() picked for the whole session (see SdStore
// detection in PwnagotchiPage). One instance == one target/BSSID.
class PcapStore {
 public:
  enum Backend { BACKEND_NONE, BACKEND_SD, BACKEND_PSRAM };

  // Total PSRAM shared across every in-flight PcapStore instance in a
  // session, so one noisy AP can't starve loot capture for the rest.
  static constexpr size_t PSRAM_BUDGET = 512 * 1024;

  ~PcapStore();

  // Opens a new pcap for `bssid`/`ssid`. `ssid` becomes part of the
  // filename (see sanitizeName()) so loot is identifiable at a glance.
  bool beginFile(Backend backend, const String &ssid, const uint8_t *bssid);
  bool writeFrame(const uint8_t *buf, size_t len);

  // Flushes + closes the SD file handle (no-op for PSRAM -- that buffer
  // stays resident so LootServer can serve it after the session ends).
  void finalize();

  // Frees any PSRAM buffer and releases its budget share, closes any SD
  // handle, and returns to BACKEND_NONE so beginFile() can be called again.
  void reset();

  bool isOpen() const { return backend_ != BACKEND_NONE; }
  Backend backend() const { return backend_; }
  const String &filename() const { return filename_; }
  const String &ssid() const { return ssid_; }
  size_t byteCount() const { return byteCount_; }

  // Only meaningful for BACKEND_PSRAM.
  const uint8_t *psramData() const { return psramBuf_; }
  size_t psramLen() const { return psramLen_; }

  // "<ssid sanitized for FAT, truncated>-<BSSID hex>", e.g.
  // "MyHomeWifi-AABBCCDDEEFF". Falls back to "hidden" for an empty SSID.
  // The BSSID suffix keeps names unique when two APs share an SSID.
  static String sanitizeName(const String &ssid, const uint8_t *bssid);

 private:
  void writeGlobalHeader();
  bool appendPsram(const uint8_t *buf, size_t len);

  Backend backend_ = BACKEND_NONE;
  String filename_;
  String ssid_;
  File file_;
  uint8_t *psramBuf_ = nullptr;
  size_t psramCap_ = 0;
  size_t psramLen_ = 0;
  size_t byteCount_ = 0;
};
