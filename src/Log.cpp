#include "Log.h"
#include <stdarg.h>

namespace {
void vlog(const char *level, const char *fmt, va_list args) {
  char buf[256];
  vsnprintf(buf, sizeof(buf), fmt, args);
  Serial.printf("[%8lu][%s] %s\n", millis(), level, buf);
}
}  // namespace

namespace Log {

void begin(unsigned long baud) {
  Serial.begin(baud);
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
