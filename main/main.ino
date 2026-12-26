#include <M5Unified.h>
#include <WiFi.h>
#include <WiFiUDP.h>
#include "wifi_config.h"   // WIFI_SSID, WIFI_PASS
#include "icons.h"         // desk_lamp_bits, floor_lamp_bits

const uint16_t GOVEE_PORT = 4003;
const int LIGHT_COUNT = 2;
const int ICON_W = 169;
const int ICON_H = 300;

struct Button {
  int x, y, w, h;
  const char* label;
  bool on;
  IPAddress ip;           // zero address for the "All" button
  const uint8_t* icon;    // bitmap data, nullptr for "All"
};

Button buttons[LIGHT_COUNT + 1];
WiFiUDP udp;

bool inside(const Button& b, int tx, int ty) {
  return tx >= b.x && tx <= b.x + b.w && ty >= b.y && ty <= b.y + b.h;
}

void sendPower(IPAddress ip, bool on) {
  const char* msg = on
    ? "{\"msg\":{\"cmd\":\"turn\",\"data\":{\"value\":1}}}"
    : "{\"msg\":{\"cmd\":\"turn\",\"data\":{\"value\":0}}}";
  udp.beginPacket(ip, GOVEE_PORT);
  udp.write((const uint8_t*)msg, strlen(msg));
  udp.endPacket();
}

void buildLayout() {
  int W = M5.Display.width();
  int H = M5.Display.height();
  int margin = W / 20;
  int gap = W / 30;
  int titleH = H / 10;
  int allH = H / 7;
  int gridTop = titleH + margin;
  int gridBottom = H - allH - margin;
  int cellW = (W - 2 * margin - gap) / 2;
  int cellH = (gridBottom - gridTop - gap) / 2;

  buttons[0] = {margin, gridTop, cellW, cellH, "Desk Lamp", false,
                IPAddress(192, 168, 1, 184), desk_lamp_bits};
  buttons[1] = {margin + cellW + gap, gridTop, cellW, cellH, "Floor Lamp", false,
                IPAddress(192, 168, 1, 185), floor_lamp_bits};
  buttons[2] = {margin, H - allH - margin / 2, W - 2 * margin, allH, "ALL ON/OFF", false,
                IPAddress(0, 0, 0, 0), nullptr};
}

void drawUI() {
  auto& d = M5.Display;
  d.fillScreen(BLACK);
  d.setTextDatum(middle_center);

  d.setTextColor(WHITE, BLACK);
  d.setTextSize(3);
  d.drawString("Govee Lights", d.width() / 2, d.height() / 20);

  for (int i = 0; i < LIGHT_COUNT; i++) {
    Button& b = buttons[i];
    uint16_t stateColor = b.on ? GREEN : DARKGREY;

    // Black button with a 4 px border showing the on/off state
    d.fillRoundRect(b.x, b.y, b.w, b.h, 20, BLACK);
    for (int t = 0; t < 4; t++) {
      d.drawRoundRect(b.x + t, b.y + t, b.w - 2 * t, b.h - 2 * t, 20, stateColor);
    }

    // Icon in the state color, centered near the top
    int cx = b.x + b.w / 2;
    d.drawBitmap(cx - ICON_W / 2, b.y + 20, b.icon, ICON_W, ICON_H,
                 (uint16_t)stateColor, (uint16_t)BLACK);

    // Label under the icon
    d.setTextColor(stateColor, BLACK);
    d.setTextSize(2);
    d.drawString(b.label, cx, b.y + b.h - 50);
  }

  // "All" button
  Button& all = buttons[LIGHT_COUNT];
  d.fillRoundRect(all.x, all.y, all.w, all.h, 20, BLUE);
  d.setTextColor(WHITE, BLUE);
  d.setTextSize(2);
  d.drawString(all.label, all.x + all.w / 2, all.y + all.h / 2);
}

void setup() {
  Serial.begin(115200);
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setRotation(0);

  Serial.printf("Width: %d, Height: %d\n", M5.Display.width(), M5.Display.height());

  M5.Display.fillScreen(BLACK);
  M5.Display.setTextColor(WHITE, BLACK);
  M5.Display.drawString("Connecting to Wi-Fi...", 20, 20);

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) delay(500);

  udp.begin(4000);
  buildLayout();
  drawUI();
}

void loop() {
  M5.update();
  auto t = M5.Touch.getDetail();

  if (t.wasPressed()) {
    for (int i = 0; i < LIGHT_COUNT; i++) {
      if (inside(buttons[i], t.x, t.y)) {
        buttons[i].on = !buttons[i].on;
        sendPower(buttons[i].ip, buttons[i].on);
        drawUI();
      }
    }

    if (inside(buttons[LIGHT_COUNT], t.x, t.y)) {
      bool anyOn = false;
      for (int i = 0; i < LIGHT_COUNT; i++) anyOn |= buttons[i].on;
      for (int i = 0; i < LIGHT_COUNT; i++) {
        buttons[i].on = !anyOn;
        sendPower(buttons[i].ip, !anyOn);
        delay(100);  // pace packets so they aren't dropped
      }
      drawUI();
    }
  }
  delay(20);
}