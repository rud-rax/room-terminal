#pragma once
#include <WiFi.h>
#include "gui/button.h"

struct Light {
  IPAddress ip;
  const uint8_t* icon;
  bool on;
  int brightness;   // 1 to 100
  Button card;      // tap to toggle
  Button minus;
  Button plus;
};

constexpr int LIGHT_COUNT = 2;
extern Light lights[LIGHT_COUNT];

void devicesBegin(uint16_t localPort);
bool handleTouch(int x, int y);   // returns true if the UI needs a redraw