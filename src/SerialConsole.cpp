#include "SerialConsole.h"
#include <Arduino.h>
#include "AppState.h"
#include "Config.h"
#include "Log.h"
#include "NetManager.h"
#include "PageManager.h"

namespace {

void printHelp() {
  Serial.println(F("=== DeskMate serial commands ==="));
  Serial.println(F("  B1                 - next page (button 1)"));
  Serial.println(F("  B2                 - context action (button 2)"));
  Serial.println(F("  WIFI <ssid> <pass> - set WiFi credentials + connect"));
  Serial.println(F("  LOC <lat> <lon>    - set manual location"));
  Serial.println(F("  LOC AUTO           - auto-geolocate (ip-api)"));
  Serial.println(F("  SERVER <host>      - companion server mDNS host"));
  Serial.println(F("  VAD <n>            - set mic VAD RMS threshold"));
  Serial.println(F("  STATUS             - print system status"));
  Serial.println(F("  RESET              - wipe saved config"));
  Serial.println(F("  HELP               - this help"));
}

void printStatus() {
  Serial.println(F("=== STATUS ==="));
  Serial.printf("WiFi      : %s\n",
                Net::isConnected() ? "connected" : "disconnected");
  if (Net::isConnected()) {
    Serial.printf("IP        : %s\n", Net::localIp().toString().c_str());
  }
  Serial.printf("Time sync : %s\n", Net::timeValid() ? "yes" : "no");
  Serial.printf("Server URL: %s\n",
                Net::serverBaseUrl().isEmpty()
                    ? "(unresolved)"
                    : Net::serverBaseUrl().c_str());
  Page *p = g_pages.current();
  Serial.printf("Page      : %s\n", p ? p->name() : "(none)");

  SensorReading r = State::sensor();
  if (r.valid) {
    Serial.printf("Sensor    : %.2f C, %.1f%% RH\n", r.tempC, r.humidity);
  } else {
    Serial.println(F("Sensor    : no reading"));
  }

  Serial.printf("Config    : ssid='%s' loc=%s(%.4f,%.4f) server='%s' vad=%u\n",
                g_config.wifiSsid().c_str(),
                g_config.locationAuto() ? "auto" : "manual", g_config.lat(),
                g_config.lon(), g_config.serverHost().c_str(),
                g_config.vadThreshold());
}

void pushButton(ButtonId b) {
  if (g_buttonQueue) xQueueSend(g_buttonQueue, &b, 0);
}

void handleLine(String line) {
  line.trim();
  if (line.isEmpty()) return;

  // Split command keyword from the remainder.
  int sp = line.indexOf(' ');
  String cmd = (sp < 0) ? line : line.substring(0, sp);
  String rest = (sp < 0) ? "" : line.substring(sp + 1);
  rest.trim();
  cmd.toUpperCase();

  if (cmd == "B1") {
    pushButton(BTN_1);
  } else if (cmd == "B2") {
    pushButton(BTN_2);
  } else if (cmd == "HELP" || cmd == "?") {
    printHelp();
  } else if (cmd == "STATUS") {
    printStatus();
  } else if (cmd == "RESET") {
    g_config.reset();
  } else if (cmd == "WIFI") {
    int s2 = rest.indexOf(' ');
    if (s2 < 0) {
      Serial.println(F("Usage: WIFI <ssid> <password>"));
      return;
    }
    String ssid = rest.substring(0, s2);
    String pass = rest.substring(s2 + 1);
    g_config.setWifi(ssid, pass);
    Net::reconnect();
  } else if (cmd == "LOC") {
    String r = rest;
    r.toUpperCase();
    if (r == "AUTO") {
      g_config.setLocationAuto();
      Serial.println(F("Location set to AUTO"));
    } else {
      int s2 = rest.indexOf(' ');
      if (s2 < 0) {
        Serial.println(F("Usage: LOC <lat> <lon> | LOC AUTO"));
        return;
      }
      float lat = rest.substring(0, s2).toFloat();
      float lon = rest.substring(s2 + 1).toFloat();
      g_config.setLocationManual(lat, lon);
      Serial.printf("Location set: %.4f, %.4f\n", lat, lon);
    }
  } else if (cmd == "SERVER") {
    if (rest.isEmpty()) {
      Serial.println(F("Usage: SERVER <hostname>"));
      return;
    }
    g_config.setServerHost(rest);
    Serial.printf("Server host set: %s.local\n", rest.c_str());
  } else if (cmd == "VAD") {
    if (rest.isEmpty()) {
      Serial.println(F("Usage: VAD <threshold>"));
      return;
    }
    g_config.setVadThreshold((uint16_t)rest.toInt());
    Serial.printf("VAD threshold set: %u\n", g_config.vadThreshold());
  } else {
    Serial.printf("Unknown command: '%s' (try HELP)\n", cmd.c_str());
  }
}

void task(void *) {
  String buffer;
  printHelp();
  for (;;) {
    while (Serial.available()) {
      char c = (char)Serial.read();
      if (c == '\n' || c == '\r') {
        if (buffer.length()) {
          handleLine(buffer);
          buffer = "";
        }
      } else {
        buffer += c;
        if (buffer.length() > 200) buffer = "";  // overflow guard
      }
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}
}  // namespace

namespace SerialConsole {
void start() {
  xTaskCreatePinnedToCore(task, "serial", 6144, nullptr, 2, nullptr, 0);
}
}  // namespace SerialConsole
