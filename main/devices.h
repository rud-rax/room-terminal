#pragma once
#include <WiFi.h>
#include "gui/button.h"
#include "gui/themes.h"

struct Light {
  const char* name;
  IPAddress ip;
  const uint8_t* icon;
  bool on;
  int brightness;   // 1 to 100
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