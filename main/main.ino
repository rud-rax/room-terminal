#include <M5Unified.h>
#include <WiFi.h>
#include "wifi_config.h"   // WIFI_SSID, WIFI_PASS
#include "clock.h"
#include "devices.h"
#include "gui/ui.h"
#include "log.h"

void setup() {
  Serial.begin(115200);
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setRotation(0);

  LOG_INFO("Width: %d, Height: %d\n", M5.Display.width(), M5.Display.height());

  M5.Display.fillScreen(COLOR_PAGE);
  M5.Display.setTextColor(COLOR_TEXT, COLOR_PAGE);
  M5.Display.drawString("Connecting to Wi-Fi...", 20, 20);

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) delay(500);

  clockBegin();
  devicesBegin(4000);
  uiDraw();
}

void loop() {
  M5.update();
  auto t = M5.Touch.getDetail();
  if (t.wasPressed()) {
    const uint32_t touchStartMs = millis();
    const bool changed = handleTouch(t.x, t.y);
    const uint32_t touchDurationMs = millis() - touchStartMs;
    if (touchDurationMs > 20) {
      LOG_DEBUG("touch handling took %lu ms\n",
                static_cast<unsigned long>(touchDurationMs));
    }
    if (changed) uiDraw();
  }
  devicesService();
  clockUpdate();
  delay(20);
}