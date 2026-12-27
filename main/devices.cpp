#include <Arduino.h>
#include <WiFiUDP.h>
#include "devices.h"
#include "gui/icons.h"
#include "gui/layout.h"

namespace {
WiFiUDP udp;
constexpr uint16_t GOVEE_PORT = 4003;
constexpr int BRIGHTNESS_STEP = 25;

// Change these if the cards control the wrong lamp.
const IPAddress TOWER_IP(192, 168, 1, 184);   // Tower card
const IPAddress LAMP_IP(192, 168, 1, 185);    // Lamp card

void send(IPAddress ip, const char* msg) {
  udp.beginPacket(ip, GOVEE_PORT);
  udp.write((const uint8_t*)msg, strlen(msg));
  udp.endPacket();
}

void setPower(IPAddress ip, bool on) {
  send(ip, on
    ? "{\"msg\":{\"cmd\":\"turn\",\"data\":{\"value\":1}}}"
    : "{\"msg\":{\"cmd\":\"turn\",\"data\":{\"value\":0}}}");
}

void setBrightness(IPAddress ip, int value) {
  char msg[96];
  snprintf(msg, sizeof(msg),
    "{\"msg\":{\"cmd\":\"brightness\",\"data\":{\"value\":%d}}}", value);
  send(ip, msg);
}
}  // namespace

Light lights[LIGHT_COUNT] = {
  {TOWER_IP, floor_lamp_bits, false, 50,
   towerCard, towerMinus, towerPlus},
  {LAMP_IP, desk_lamp_bits, false, 50,
   lampCard, lampMinus, lampPlus},
};

void brightnessUp(Light& l) {
  l.brightness = min(100, l.brightness + BRIGHTNESS_STEP);
  if (!l.on) {
    l.on = true;
    setPower(l.ip, true);
    delay(50);   // pace packets so they aren't dropped
  }
  setBrightness(l.ip, l.brightness);
}

void brightnessDown(Light& l) {
  if (!l.on) return;   // already off, nothing to reduce
  if (l.brightness <= BRIGHTNESS_STEP) {
    l.on = false;
    setPower(l.ip, false);
  } else {
    l.brightness -= BRIGHTNESS_STEP;
    setBrightness(l.ip, l.brightness);
  }
}




void devicesBegin(uint16_t localPort) {
  udp.begin(localPort);
}

bool handleTouch(int x, int y) {
  bool changed = false;

  for (Light& l : lights) {
    if (l.card.contains(x, y)) {
      l.on = !l.on;
      setPower(l.ip, l.on);
      changed = true;
    } else if (l.plus.contains(x, y)) {
      brightnessUp(l);
      changed = true;
    } else if (l.minus.contains(x, y)) {
      brightnessDown(l);
      changed = true;
    }
  }

  if (allButton.contains(x, y)) {
    bool anyOn = false;
    for (const Light& l : lights) anyOn |= l.on;
    for (Light& l : lights) {
      l.on = !anyOn;
      setPower(l.ip, l.on);
      delay(100);
    }
    changed = true;
  }

  return changed;
}