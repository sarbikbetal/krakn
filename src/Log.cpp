#include "Log.h"
#include <stdarg.h>

namespace {
void vlog(const char *level, const char *fmt, va_list args) {
  char buf[256];
  vsnprintf(buf, sizeof(buf), fmt, args);
  char line[288];
  int n = snprintf(line, sizeof(line), "[%8lu][%s] %s\n", millis(), level, buf);
  if (n <= 0) return;
  if (n >= (int)sizeof(line)) n = (int)sizeof(line) - 1;
  // USB-CDC write blocks once the host TX FIFO fills (serial monitor paused,
  // or no reader). That stall used to freeze whichever task logged -- UI
  // included, which is the button-dispatch path. Drop the line instead.
  int avail = Serial.availableForWrite();
  if (avail >= 0 && avail < n) return;
  Serial.write((const uint8_t *)line, (size_t)n);
}
}  // namespace

namespace Log {

void begin(unsigned long baud) {
  Serial.begin(baud);
  Serial.setTxTimeoutMs(0);
}

void info(const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  vlog("INFO", fmt, args);
  va_end(args);
}

void warn(const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  vlog("WARN", fmt, args);
  va_end(args);
}

void err(const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  vlog("ERR ", fmt, args);
  va_end(args);
}

}  // namespace Log
