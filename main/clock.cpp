#include <Arduino.h>
#include <time.h>
#include "clock.h"
#include "gui/layout.h"
#include "gui/ui.h"

namespace {
constexpr char TZ_PACIFIC[] = "PST8PDT,M3.2.0,M11.1.0";
char clockText[16] = "--:--";
char clockMinute[16] = "--:--";
uint32_t clockNextCheck = 0;
uint32_t clockSyncStart = 0;
bool clockNtpSuccessLogged = false;
bool clockNtpErrorLogged = false;
}

void clockBegin() {
  configTzTime(TZ_PACIFIC, "pool.ntp.org", "time.nist.gov");
  clockSyncStart = millis();
  clockNextCheck = millis() + 1000;
}

const char* clockGetText() {
  return clockText;
}

void clockUpdate() {
  if ((int32_t)(millis() - clockNextCheck) < 0) return;

  tm localTime;
  if (getLocalTime(&localTime, 0)) {
    snprintf(clockText, sizeof(clockText), "%02d:%02d",
             localTime.tm_hour, localTime.tm_min);

    if (strcmp(clockText, clockMinute) != 0) {
      strcpy(clockMinute, clockText);
      drawClock();
    }

    if (!clockNtpSuccessLogged) {
      Serial.printf("NTP time synchronized (Pacific): %s\n", clockText);
      clockNtpSuccessLogged = true;
    }
  } else {
    strcpy(clockText, "--:--");

    if (strcmp(clockText, clockMinute) != 0) {
      strcpy(clockMinute, clockText);
      drawClock();
    }

    if (!clockNtpErrorLogged &&
        (uint32_t)(millis() - clockSyncStart) >= 30000) {
      Serial.printf("%s\n",
                    "NTP sync error: no time received after 30 seconds");
      clockNtpErrorLogged = true;
    }
  }

  clockNextCheck = millis() + 1000;
}
