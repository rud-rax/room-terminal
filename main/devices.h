#pragma once
#include <stdint.h>
#include <WiFi.h>
#include "gui/button.h"
#include "gui/themes.h"

enum class Level : uint8_t {
  Off = 0,
  Low = 1,
  Medium = 2,
  High = 3,
  Max = 4,
};

class LevelMap {
 public:
  static int toPercent(Level level);
  static const char* name(Level level);
  static Level increase(Level level);
  static Level decrease(Level level);
};

struct Light {
  const char* name;
  IPAddress ip;
  const uint8_t* icon;
  Level level;
  uint8_t r;
  uint8_t g;
  uint8_t b;
  Button card;      // tap to toggle
  Button minus;
  Button plus;
};

constexpr int LIGHT_COUNT = GENERATED_LIGHT_COUNT;
extern Light lights[LIGHT_COUNT];
extern int currentTheme;

void devicesBegin(uint16_t localPort);
void devicesService();
void applyTheme(int index);
void nextTheme();
const char* activeThemeName();
bool handleTouch(int x, int y);   // returns true if the UI needs a redraw