#include <Arduino.h>
#include <WiFiUDP.h>
#include "devices.h"
#include "gui/icons.h"
#include "gui/layout.h"
#include "log.h"

namespace {
WiFiUDP udp;
constexpr uint16_t GOVEE_PORT = 4003;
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

struct LevelInfo {
  Level level;
  uint8_t percent;
  const char* name;
};

constexpr LevelInfo LEVEL_INFO[] = {
  {Level::Off, 0, "OFF"},
  {Level::Low, 25, "LOW"},
  {Level::Medium, 50, "MEDIUM"},
  {Level::High, 75, "HIGH"},
  {Level::Max, 100, "MAX"},
};

int levelIndex(Level level) {
  for (int i = 0; i < sizeof(LEVEL_INFO) / sizeof(LEVEL_INFO[0]); ++i) {
    if (LEVEL_INFO[i].level == level) return i;
  }
  return -1;
}

static_assert(GENERATED_LIGHT_COUNT == 2,
              "The current Tab5 layout supports exactly two lights");

void queueSend(IPAddress ip, const char* msg) {
  if (qCount == QUEUE_SIZE) {
    LOG_ERROR("UDP send queue full; dropping packet\n");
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

void setLightLevel(
    Light& light, Level level,
    const ThemeLightSetting* themeSetting = nullptr) {
  const Level oldLevel = light.level;
  const int percent = LevelMap::toPercent(level);
  if (level != Level::Off && percent == 0) {
    LOG_ERROR("invalid level for light=%s\n", light.name);
    return;
  }

  if (level == Level::Off) {
    setPower(light.ip, false);
  } else if (themeSetting != nullptr) {
    light.r = themeSetting->red;
    light.g = themeSetting->green;
    light.b = themeSetting->blue;
    setColor(light.ip, light.r, light.g, light.b);
    setBrightness(light.ip, percent);
    setPower(light.ip, true);
  } else {
    const bool turningOn = oldLevel == Level::Off;
    if (turningOn) setPower(light.ip, true);
    setBrightness(light.ip, percent);
    if (turningOn) setColor(light.ip, light.r, light.g, light.b);
  }

  light.level = level;
}
}  // namespace

Light lights[LIGHT_COUNT] = {
  {GENERATED_LIGHTS[0].name,
   IPAddress(GENERATED_LIGHTS[0].ip[0], GENERATED_LIGHTS[0].ip[1],
             GENERATED_LIGHTS[0].ip[2], GENERATED_LIGHTS[0].ip[3]),
   floor_lamp_bits, Level::Off, 255, 255, 255,
   towerCard, towerMinus, towerPlus},
  {GENERATED_LIGHTS[1].name,
   IPAddress(GENERATED_LIGHTS[1].ip[0], GENERATED_LIGHTS[1].ip[1],
             GENERATED_LIGHTS[1].ip[2], GENERATED_LIGHTS[1].ip[3]),
   desk_lamp_bits, Level::Off, 255, 255, 255,
   lampCard, lampMinus, lampPlus},
};

int currentTheme = -1;

int LevelMap::toPercent(Level level) {
  const int index = levelIndex(level);
  return index >= 0 ? LEVEL_INFO[index].percent : 0;
}

const char* LevelMap::name(Level level) {
  const int index = levelIndex(level);
  return index >= 0 ? LEVEL_INFO[index].name : "OFF";
}

Level LevelMap::increase(Level level) {
  const int index = levelIndex(level);
  return index >= 0 && index + 1 < sizeof(LEVEL_INFO) / sizeof(LEVEL_INFO[0])
      ? LEVEL_INFO[index + 1].level
      : level;
}

Level LevelMap::decrease(Level level) {
  const int index = levelIndex(level);
  if (index < 0) return Level::Off;
  return index > 1 ? LEVEL_INFO[index - 1].level : LEVEL_INFO[index].level;
}

const char* activeThemeName() {
  return currentTheme >= 0 && currentTheme < GENERATED_THEME_COUNT
      ? GENERATED_THEMES[currentTheme].name
      : "Theme";
}

void applyTheme(int index) {
  if (index < 0 || index >= GENERATED_THEME_COUNT) {
    LOG_ERROR("Cannot apply theme: invalid index %d\n", index);
    return;
  }

  const ThemeDefinition& theme = GENERATED_THEMES[index];
  currentTheme = index;
  LOG_INFO("applying theme=%s\n", theme.name);

  for (int i = 0; i < LIGHT_COUNT; ++i) {
    Light& light = lights[i];
    const ThemeLightSetting& setting = theme.lights[i];
    setLightLevel(light, static_cast<Level>(setting.level), &setting);
  }
}

void nextTheme() {
  int index = currentTheme + 1;
  if (index >= GENERATED_THEME_COUNT) index = 0;
  applyTheme(index);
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
  const char* action = nullptr;
  Light* touchedLight = nullptr;
  bool allTouched = false;
  Level allLevel = Level::Off;

  for (Light& l : lights) {
    if (l.card.contains(x, y)) {
      setLightLevel(l, l.level == Level::Off ? Level::Medium : Level::Off);
      changed = true;
      action = "card";
      touchedLight = &l;
    } else if (l.plus.contains(x, y)) {
      action = "plus";
      touchedLight = &l;
      const Level nextLevel = LevelMap::increase(l.level);
      if (nextLevel != l.level) {
        setLightLevel(l, nextLevel);
        changed = true;
      }
    } else if (l.minus.contains(x, y)) {
      action = "minus";
      touchedLight = &l;
      const Level nextLevel = LevelMap::decrease(l.level);
      if (nextLevel != l.level) {
        setLightLevel(l, nextLevel);
        changed = true;
      }
    }
  }

  if (allButton.contains(x, y)) {
    bool anyOn = false;
    for (const Light& l : lights) anyOn |= l.level != Level::Off;
    const Level level = anyOn ? Level::Off : Level::Medium;
    allLevel = level;
    allTouched = true;
    for (int i = 0; i < LIGHT_COUNT; ++i) {
      Light& l = lights[i];
      setLightLevel(l, level);
    }
    changed = true;
  }

  if (themeButton.contains(x, y)) {
    nextTheme();
    changed = true;
  } else if (touchedLight != nullptr) {
    LOG_DEBUG("%s action=%s light=%s level=%s ip=%s\n",
              changed ? "manual change" : "touch no-op", action,
              touchedLight->name, LevelMap::name(touchedLight->level),
              touchedLight->ip.toString().c_str());
  } else if (allTouched) {
    LOG_DEBUG("manual change action=all level=%s %s@%s %s@%s\n",
              LevelMap::name(allLevel),
              lights[0].name, lights[0].ip.toString().c_str(),
              lights[1].name, lights[1].ip.toString().c_str());
  }

  return changed;
}