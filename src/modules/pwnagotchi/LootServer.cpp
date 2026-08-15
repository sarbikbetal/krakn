#include "LootServer.h"
#include <SD.h>
#include <WebServer.h>
#include "HandshakeSniffer.h"
#include "Log.h"
#include "SdStore.h"

namespace {
WebServer *server = nullptr;
HandshakeSniffer *sniffer = nullptr;

String htmlEscape(const String &s) {
  String out = s;
  out.replace("&", "&amp;");
  out.replace("<", "&lt;");
  out.replace(">", "&gt;");
  return out;
}

String lootBaseName(const String &name) {
  int slash = name.lastIndexOf('/');
  return slash >= 0 ? name.substring(slash + 1) : name;
}

void appendPsramItems(String &body, bool &any) {
  if (!sniffer) return;
  for (int i = 0; i < sniffer->targetCount(); i++) {
    const auto &t = sniffer->targetAt(i);
    if (t.store.backend() != PcapStore::BACKEND_PSRAM ||
        t.store.psramLen() == 0) {
      continue;
    }
    body += "<li><a href=\"/dl?f=" + String(i) + "\">" +
            htmlEscape(t.store.filename()) + "</a> (" +
            String(t.store.psramLen()) + " bytes)</li>";
    any = true;
  }
}

void appendSdItems(String &body, bool &any) {
  if (!SdStore::present()) return;
  File dir = SD.open("/loot");
  if (!dir) return;
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    if (f.isDirectory()) continue;
    String name = lootBaseName(f.name());
    if (name.isEmpty()) continue;
    body += "<li><a href=\"/dl?f=" + name + "\">" + htmlEscape(name) +
            "</a> (" + String(f.size()) + " bytes)</li>";
    any = true;
  }
  dir.close();
}

bool sendPsram(int idx) {
  if (!sniffer) return false;
  if (idx < 0 || idx >= sniffer->targetCount()) return false;
  const auto &t = sniffer->targetAt(idx);
  if (t.store.backend() != PcapStore::BACKEND_PSRAM || !t.store.psramData() ||
      t.store.psramLen() == 0) {
    return false;
  }
  server->sendHeader("Content-Disposition",
                      "attachment; filename=" + t.store.filename());
  server->setContentLength(t.store.psramLen());
  server->send(200, "application/vnd.tcpdump.pcap", "");
  server->sendContent((const char *)t.store.psramData(), t.store.psramLen());
  return true;
}

bool sendSd(const String &name) {
  if (!SdStore::present() || name.isEmpty() || name.indexOf('/') >= 0) {
    return false;
  }
  String path = "/loot/" + name;
  File file = SD.open(path);
  if (!file || file.isDirectory()) {
    if (file) file.close();
    return false;
  }
  server->sendHeader("Content-Disposition", "attachment; filename=" + name);
  server->streamFile(file, "application/vnd.tcpdump.pcap");
  file.close();
  return true;
}

void handleIndex() {
  String body =
      "<html><head><meta name=viewport content='width=device-width,"
      "initial-scale=1'><title>DeskMate Loot</title></head><body>"
      "<h2>Brucegotchi loot</h2><ul>";
  bool any = false;
  appendPsramItems(body, any);
  appendSdItems(body, any);
  if (!any) body += "<li><i>No loot yet</i></li>";
  body += "</ul></body></html>";
  server->send(200, "text/html", body);
}

void handleDownload() {
  String f = server->arg("f");
  if (f.isEmpty()) {
    server->send(404, "text/plain", "not found");
    return;
  }
  // Numeric f = in-PSRAM target index; anything else is an SD /loot name.
  bool numeric = true;
  for (unsigned i = 0; i < f.length(); i++) {
    if (f[i] < '0' || f[i] > '9') {
      numeric = false;
      break;
    }
  }
  if (numeric && sendPsram(f.toInt())) return;
  if (sendSd(lootBaseName(f))) return;
  server->send(404, "text/plain", "not found");
}
}  // namespace

namespace LootServer {

void begin(PcapStore::Backend /*backendIn*/, HandshakeSniffer *snifferIn) {
  end();  // idempotent: drop any previous server before allocating a new one
  sniffer = snifferIn;
  // Remount so Hotspot / exfil can list /loot after a capture page unmounted.
  SdStore::begin();
  server = new WebServer(80);
  server->on("/", handleIndex);
  server->on("/dl", handleDownload);
  server->begin();
  Log::info("LootServer: listening on :80");
}

void loop() {
  if (server) server->handleClient();
}

void end() {
  if (server) {
    server->stop();
    delete server;
    server = nullptr;
  }
  sniffer = nullptr;
}

}  // namespace LootServer
