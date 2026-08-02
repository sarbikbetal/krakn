#include "LootServer.h"
#include <SD.h>
#include <WebServer.h>
#include "HandshakeSniffer.h"
#include "Log.h"

namespace {
WebServer *server = nullptr;
PcapStore::Backend backend = PcapStore::BACKEND_NONE;
HandshakeSniffer *sniffer = nullptr;

String htmlEscape(const String &s) {
  String out = s;
  out.replace("&", "&amp;");
  out.replace("<", "&lt;");
  out.replace(">", "&gt;");
  return out;
}

void handleIndex() {
  String body =
      "<html><head><meta name=viewport content='width=device-width,"
      "initial-scale=1'><title>DeskMate Loot</title></head><body>"
      "<h2>Brucegotchi loot</h2><ul>";
  bool any = false;

  if (backend == PcapStore::BACKEND_SD) {
    File dir = SD.open("/loot");
    if (dir) {
      for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
        if (f.isDirectory()) continue;
        String name = f.name();
        body += "<li><a href=\"/dl?f=" + name + "\">" + htmlEscape(name) +
                "</a> (" + String(f.size()) + " bytes)</li>";
        any = true;
      }
      dir.close();
    }
  } else if (sniffer) {
    for (int i = 0; i < sniffer->targetCount(); i++) {
      const auto &t = sniffer->targetAt(i);
      if (t.store.backend() != PcapStore::BACKEND_PSRAM ||
          t.store.psramLen() == 0) {
        continue;
      }
      body += "<li><a href=\"/dl?f=" + String(i) + "\">" +
              htmlEscape(t.ssid) + "</a> (" + String(t.store.psramLen()) +
              " bytes)</li>";
      any = true;
    }
  }

  if (!any) body += "<li><i>No loot yet</i></li>";
  body += "</ul></body></html>";
  server->send(200, "text/html", body);
}

void handleDownload() {
  String f = server->arg("f");

  if (backend == PcapStore::BACKEND_SD) {
    String path = "/loot/" + f;
    File file = SD.open(path);
    if (!file) {
      server->send(404, "text/plain", "not found");
      return;
    }
    server->sendHeader("Content-Disposition", "attachment; filename=" + f);
    server->streamFile(file, "application/vnd.tcpdump.pcap");
    file.close();
    return;
  }

  if (!sniffer) {
    server->send(404, "text/plain", "not found");
    return;
  }
  int idx = f.toInt();
  if (idx < 0 || idx >= sniffer->targetCount()) {
    server->send(404, "text/plain", "not found");
    return;
  }
  const auto &t = sniffer->targetAt(idx);
  if (t.store.backend() != PcapStore::BACKEND_PSRAM || !t.store.psramData()) {
    server->send(404, "text/plain", "not found");
    return;
  }
  server->sendHeader("Content-Disposition",
                      "attachment; filename=" + t.store.filename());
  server->setContentLength(t.store.psramLen());
  server->send(200, "application/vnd.tcpdump.pcap", "");
  server->sendContent((const char *)t.store.psramData(), t.store.psramLen());
}
}  // namespace

namespace LootServer {

void begin(PcapStore::Backend backendIn, HandshakeSniffer *snifferIn) {
  end();  // idempotent: drop any previous server before allocating a new one
  backend = backendIn;
  sniffer = snifferIn;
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
