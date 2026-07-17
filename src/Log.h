#pragma once
#include <Arduino.h>

// Simple Serial-based logging: the standing debug/info channel.
namespace Log {
void begin(unsigned long baud);
void info(const char *fmt, ...);
void warn(const char *fmt, ...);
void err(const char *fmt, ...);
}
