#include <Arduino.h>
#include <WiFiUDP.h>
#include "devices.h"
#include "gui/icons.h"
#include "gui/layout.h"

namespace {
WiFiUDP udp;
constexpr uint16_t GOVEE_PORT = 4003;
constexpr int BRIGHTNESS_STEP = 25;
constexpr uint16_t PACKET_DELAY_MS = 50;
constexpr uint8_t QUEUE_SIZE = 32;

struct Pending {
  IPAddress ip;
  char msg[128];
};

Pending sendQueue[QUEUE_SIZE];
uint8_t qHead = 0;
uint8_t qCount = 0;
uint32_t lastSentMs = 0;

static_assert(GENERATED_LIGHT_COUNT == 2,
              "The current Tab5 layout supports exactly two lights");

void queueSend(IPAddress ip, const char* msg) {
  if (qCount == QUEUE_SIZE) {
    Serial.printf("UDP send queue full; dropping packet\n");
    return;
  }

  const uint8_t tail = (qHead + qCount) % QUEUE_SIZE;
  sendQueue[tail].ip = ip;
  strncpy(sendQueue[tail].msg, msg, sizeof(sendQueue[tail].msg) - 1);
  sendQueue[tail].msg[sizeof(sendQueue[tail].msg) - 1] = '\0';
  ++qCount;
}

void setPower(IPAddress ip, bool on) {
  queueSend(ip, on
    ? "{\"msg\":{\"cmd\":\"turn\",\"data\":{\"value\":1}}}"
    : "{\"msg\":{\"cmd\":\"turn\",\"data\":{\"value\":0}}}");
}

void setBrightness(IPAddress ip, int value) {
  char msg[96];
  snprintf(msg, sizeof(msg),
    "{\"msg\":{\"cmd\":\"brightness\",\"data\":{\"value\":%d}}}", value);
  queueSend(ip, msg);
}

void setColor(IPAddress ip, uint8_t red, uint8_t green, uint8_t blue) {
  char msg[128];
  snprintf(msg, sizeof(msg),
    "{\"msg\":{\"cmd\":\"colorwc\",\"data\":{\"color\":{\"r\":%u,\"g\":%u,\"b\":%u},\"colorTemInKelvin\":0}}}",
    static_cast<unsigned>(red), static_cast<unsigned>(green),
    static_cast<unsigned>(blue));
  queueSend(ip, msg);
}

void logManualChange(const Light& light, const char* change) {
  Serial.printf("Manual change: %s %s\n", light.name, change);
}
}  // namespace

Light lights[LIGHT_COUNT] = {
  {GENERATED_LIGHTS[0].name,
   IPAddress(GENERATED_LIGHTS[0].ip[0], GENERATED_LIGHTS[0].ip[1],
             GENERATED_LIGHTS[0].ip[2], GENERATED_LIGHTS[0].ip[3]),
   floor_lamp_bits, false, 50, 255, 255, 255,
   towerCard, towerMinus, towerPlus},
  {GENERATED_LIGHTS[1].name,
   IPAddress(GENERATED_LIGHTS[1].ip[0], GENERATED_LIGHTS[1].ip[1],
             GENERATED_LIGHTS[1].ip[2], GENERATED_LIGHTS[1].ip[3]),
   desk_lamp_bits, false, 50, 255, 255, 255,
   lampCard, lampMinus, lampPlus},
};

int currentTheme = -1;

const char* activeThemeName() {
  return currentTheme >= 0 && currentTheme < GENERATED_THEME_COUNT
      ? GENERATED_THEMES[currentTheme].name
      : "Theme";
}

void applyTheme(int index) {
  if (index < 0 || index >= GENERATED_THEME_COUNT) {
    Serial.printf("Cannot apply theme: invalid index %d\n", index);
    return;
  }

  const ThemeDefinition& theme = GENERATED_THEMES[index];
  currentTheme = index;
  Serial.printf("Applying theme: %s\n", theme.name);

  for (int i = 0; i < LIGHT_COUNT; ++i) {
    Light& light = lights[i];
    const ThemeLightSetting& setting = theme.lights[i];

    light.brightness = setting.brightness;
    light.r = setting.red;
    light.g = setting.green;
    light.b = setting.blue;
    light.on = setting.power;

    if (setting.power) {
      setColor(light.ip, light.r, light.g, light.b);
      setBrightness(light.ip, light.brightness);
      setPower(light.ip, true);
    } else {
      setPower(light.ip, false);
    }

    String ip = light.ip.toString();
    Serial.printf("Theme %s: %s ip=%s power=%s brightness=%d color=%u,%u,%u\n",
                  theme.name, light.name, ip.c_str(),
                  setting.power ? "on" : "off", light.brightness,
                  static_cast<unsigned>(light.r),
                  static_cast<unsigned>(light.g),
                  static_cast<unsigned>(light.b));

  }
}

void nextTheme() {
  int index = currentTheme + 1;
  if (index >= GENERATED_THEME_COUNT) index = 0;
  applyTheme(index);
}

void brightnessUp(Light& l) {
  l.brightness = min(100, l.brightness + BRIGHTNESS_STEP);
  if (!l.on) {
    l.on = true;
    setPower(l.ip, true);
  }
  setBrightness(l.ip, l.brightness);
  char change[48];
  snprintf(change, sizeof(change), "power=on brightness=%d", l.brightness);
  logManualChange(l, change);
}

void brightnessDown(Light& l) {
  if (!l.on) return;   // already off, nothing to reduce
  if (l.brightness <= BRIGHTNESS_STEP) {
    l.on = false;
    setPower(l.ip, false);
    char change[48];
    snprintf(change, sizeof(change), "power=off brightness=%d", l.brightness);
    logManualChange(l, change);
  } else {
    l.brightness -= BRIGHTNESS_STEP;
    setBrightness(l.ip, l.brightness);
    char change[32];
    snprintf(change, sizeof(change), "brightness=%d", l.brightness);
    logManualChange(l, change);
  }
}




void devicesBegin(uint16_t localPort) {
  udp.begin(localPort);
}

void devicesService() {
  if (qCount == 0 || millis() - lastSentMs < PACKET_DELAY_MS) return;

  Pending& pending = sendQueue[qHead];
  udp.beginPacket(pending.ip, GOVEE_PORT);
  udp.write(reinterpret_cast<const uint8_t*>(pending.msg), strlen(pending.msg));
  udp.endPacket();

  qHead = (qHead + 1) % QUEUE_SIZE;
  --qCount;
  lastSentMs = millis();
}

bool handleTouch(int x, int y) {
  bool changed = false;

  for (Light& l : lights) {
    if (l.card.contains(x, y)) {
      l.on = !l.on;
      setPower(l.ip, l.on);
      logManualChange(l, l.on ? "power=on" : "power=off");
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
    for (int i = 0; i < LIGHT_COUNT; ++i) {
      Light& l = lights[i];
      l.on = !anyOn;
      setPower(l.ip, l.on);
      logManualChange(l, l.on ? "power=on" : "power=off");
    }
    changed = true;
  }

  if (themeButton.contains(x, y)) {
    nextTheme();
    changed = true;
  }

  return changed;
}