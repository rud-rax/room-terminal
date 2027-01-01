#pragma once

#include <Arduino.h>
#include <stdarg.h>
#include <stdio.h>

#ifndef LOG_LEVEL
#define LOG_LEVEL 0
#endif

enum class LogLevel : uint8_t {
  Off = 0,
  Error = 1,
  Info = 2,
  Debug = 3,
};

inline void logWrite(LogLevel level, const char* format, ...) {
  if (LOG_LEVEL == 0 || LOG_LEVEL < static_cast<int>(level)) return;

  char message[192];
  va_list args;
  va_start(args, format);
  const int length = vsnprintf(message, sizeof(message), format, args);
  va_end(args);

  if (length <= 0 || static_cast<size_t>(length) >= sizeof(message)) return;
  if (Serial.availableForWrite() < length) return;

  Serial.write(
      reinterpret_cast<const uint8_t*>(message), static_cast<size_t>(length));
}

#define LOG_ERROR(...) \
  do { if (LOG_LEVEL >= 1) logWrite(LogLevel::Error, "[ERROR] " __VA_ARGS__); } while (0)
#define LOG_INFO(...) \
  do { if (LOG_LEVEL >= 2) logWrite(LogLevel::Info, "[INFO] " __VA_ARGS__); } while (0)
#define LOG_DEBUG(...) \
  do { if (LOG_LEVEL >= 3) logWrite(LogLevel::Debug, "[DEBUG] " __VA_ARGS__); } while (0)
