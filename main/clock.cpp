#include <Arduino.h>
#include <time.h>
#include "clock.h"
#include "gui/ui.h"

namespace {
constexpr char TZ_PACIFIC[] = "PST8PDT,M3.2.0,M11.1.0";
uint32_t clockSyncStart = 0;
uint32_t nextHeaderCheck = 0;
bool clockNtpSuccessLogged = false;
bool clockNtpErrorLogged = false;
bool headerTimeValid = false;
tm displayedLocalTime{};

bool sameDisplayedMinute(const tm& left, const tm& right) {
  return left.tm_mon == right.tm_mon &&
         left.tm_mday == right.tm_mday &&
         left.tm_wday == right.tm_wday &&
         left.tm_hour == right.tm_hour &&
         left.tm_min == right.tm_min;
}

bool readLocalTime(tm* localTime) {
  if (getLocalTime(localTime, 0)) {
    if (!clockNtpSuccessLogged) {
      Serial.printf("[INFO] NTP time synchronized (Pacific): %04d-%02d-%02d %02d:%02d\n",
                    localTime->tm_year + 1900, localTime->tm_mon + 1,
                    localTime->tm_mday, localTime->tm_hour, localTime->tm_min);
      clockNtpSuccessLogged = true;
    }
    return true;
  }

  if (!clockNtpErrorLogged &&
      (uint32_t)(millis() - clockSyncStart) >= 30000) {
    Serial.printf("[ERROR] %s\n", "NTP sync error: no time received after 30 seconds");
    clockNtpErrorLogged = true;
  }
  return false;
}
}

void clockBegin() {
  configTzTime(TZ_PACIFIC, "pool.ntp.org", "time.nist.gov");
  clockSyncStart = millis();
}

void clockUpdate() {
  if ((int32_t)(millis() - nextHeaderCheck) < 0) return;
  nextHeaderCheck = millis() + 1000;

  tm localTime;
  if (readLocalTime(&localTime)) {
    if (!headerTimeValid || !sameDisplayedMinute(localTime, displayedLocalTime)) {
      displayedLocalTime = localTime;
      headerTimeValid = true;
      drawHeader(&displayedLocalTime);
    } else {
      displayedLocalTime = localTime;
    }
  } else if (headerTimeValid) {
    headerTimeValid = false;
    drawHeader(nullptr);
  }
}

void clockDrawHeader() {
  drawHeader(headerTimeValid ? &displayedLocalTime : nullptr);
}
