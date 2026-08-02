#include "PcapStore.h"
#include <SD.h>
#include <esp_timer.h>
#include <string.h>
#include "Log.h"
#include "SdStore.h"

namespace {
constexpr uint32_t PCAP_MAGIC = 0xa1b2c3d4;
constexpr uint16_t PCAP_VERSION_MAJOR = 2;
constexpr uint16_t PCAP_VERSION_MINOR = 4;
constexpr uint32_t LINKTYPE_IEEE802_11 = 105;
// Real handshake sessions (one beacon + up to 4 EAPOL frames, each up to
// ~512 bytes) fit in a few KB; this cap is generous headroom -- see
// PcapStore::PSRAM_BUDGET for the session-wide total.
// Headroom for one beacon + up to 4 large EAPOL frames (M3+GTK ~512B).
constexpr size_t PER_FILE_PSRAM_CAP = 16 * 1024;

// Shared across every PcapStore instance in the process (mirrors the
// process-wide "only one active session" assumption WifiChannelScanner
// documents) -- tracks how much of PSRAM_BUDGET is currently spoken for.
size_t g_psramUsed = 0;

#pragma pack(push, 1)
struct PcapGlobalHeader {
  uint32_t magic;
  uint16_t versionMajor;
  uint16_t versionMinor;
  int32_t thisZone;
  uint32_t sigFigs;
  uint32_t snapLen;
  uint32_t network;
};
struct PcapRecordHeader {
  uint32_t tsSec;
  uint32_t tsUsec;
  uint32_t inclLen;
  uint32_t origLen;
};
#pragma pack(pop)
}  // namespace

String PcapStore::sanitizeName(const String &ssidIn, const uint8_t *bssid) {
  String ssid = ssidIn;
  ssid.trim();
  if (ssid.isEmpty()) ssid = "hidden";
  if (ssid.length() > 24) ssid = ssid.substring(0, 24);

  String out;
  out.reserve(ssid.length());
  for (size_t i = 0; i < ssid.length(); i++) {
    char c = ssid[i];
    bool badChar = c == '\\' || c == '/' || c == ':' || c == '*' ||
                   c == '?' || c == '"' || c == '<' || c == '>' ||
                   c == '|' || c == ' ';
    out += badChar ? '_' : c;
  }

  char mac[13];
  snprintf(mac, sizeof(mac), "%02X%02X%02X%02X%02X%02X", bssid[0], bssid[1],
           bssid[2], bssid[3], bssid[4], bssid[5]);
  out += '-';
  out += mac;
  return out;
}

PcapStore::~PcapStore() { reset(); }

bool PcapStore::beginFile(Backend backend, const String &ssid,
                          const uint8_t *bssid) {
  reset();
  ssid_ = ssid.isEmpty() ? "hidden" : ssid;
  String base = sanitizeName(ssid, bssid);

  if (backend == BACKEND_SD) {
    if (!SdStore::ensureLootDir()) {
      Log::warn("PcapStore: SD /loot unavailable, dropping %s", base.c_str());
      return false;
    }
    filename_ = "/loot/" + base + ".pcap";
    file_ = SD.open(filename_, FILE_WRITE);
    if (!file_) {
      Log::err("PcapStore: could not open %s", filename_.c_str());
      filename_ = "";
      return false;
    }
  } else if (backend == BACKEND_PSRAM) {
    if (g_psramUsed + PER_FILE_PSRAM_CAP > PSRAM_BUDGET) {
      Log::warn("PcapStore: PSRAM loot budget exhausted, dropping %s",
                 base.c_str());
      return false;
    }
    psramBuf_ = (uint8_t *)ps_malloc(PER_FILE_PSRAM_CAP);
    if (!psramBuf_) {
      Log::err("PcapStore: ps_malloc failed for %s", base.c_str());
      return false;
    }
    psramCap_ = PER_FILE_PSRAM_CAP;
    g_psramUsed += PER_FILE_PSRAM_CAP;
    filename_ = base + ".pcap";
  } else {
    return false;
  }

  backend_ = backend;
  byteCount_ = 0;
  psramLen_ = 0;
  writeGlobalHeader();
  return true;
}

void PcapStore::writeGlobalHeader() {
  PcapGlobalHeader hdr = {PCAP_MAGIC,   PCAP_VERSION_MAJOR, PCAP_VERSION_MINOR,
                          0,           0,                  65535,
                          LINKTYPE_IEEE802_11};
  if (backend_ == BACKEND_SD) {
    file_.write((const uint8_t *)&hdr, sizeof(hdr));
  } else if (backend_ == BACKEND_PSRAM) {
    appendPsram((const uint8_t *)&hdr, sizeof(hdr));
  }
}

bool PcapStore::appendPsram(const uint8_t *buf, size_t len) {
  if (psramLen_ + len > psramCap_) return false;
  memcpy(psramBuf_ + psramLen_, buf, len);
  psramLen_ += len;
  return true;
}

bool PcapStore::writeFrame(const uint8_t *buf, size_t len) {
  if (backend_ == BACKEND_NONE || len == 0) return false;
  uint64_t nowUs = (uint64_t)esp_timer_get_time();
  PcapRecordHeader rec = {(uint32_t)(nowUs / 1000000ULL),
                          (uint32_t)(nowUs % 1000000ULL), (uint32_t)len,
                          (uint32_t)len};
  if (backend_ == BACKEND_SD) {
    file_.write((const uint8_t *)&rec, sizeof(rec));
    file_.write(buf, len);
    file_.flush();
  } else {
    if (!appendPsram((const uint8_t *)&rec, sizeof(rec))) return false;
    if (!appendPsram(buf, len)) return false;
  }
  byteCount_ += sizeof(rec) + len;
  return true;
}

void PcapStore::finalize() {
  if (backend_ == BACKEND_SD && file_) {
    file_.close();
  }
}

void PcapStore::reset() {
  finalize();
  if (psramBuf_) {
    free(psramBuf_);
    psramBuf_ = nullptr;
    g_psramUsed -= psramCap_;
  }
  psramCap_ = 0;
  psramLen_ = 0;
  byteCount_ = 0;
  filename_ = "";
  ssid_ = "";
  backend_ = BACKEND_NONE;
}
