#pragma once
#include <stdint.h>

struct GeneratedLightConfig {
  const char* name;
  const char* model;
  uint8_t ip[4];
};

constexpr int GENERATED_LIGHT_COUNT = 2;

struct ThemeLightSetting {
  const char* lightName;
  bool power;
  uint8_t brightness;
  uint8_t red;
  uint8_t green;
  uint8_t blue;
};

struct ThemeDefinition {
  const char* name;
  ThemeLightSetting lights[GENERATED_LIGHT_COUNT];
};

constexpr GeneratedLightConfig GENERATED_LIGHTS[GENERATED_LIGHT_COUNT] = {
  {"Tower", "H6004", {192, 168, 1, 185}},
  {"Lamp", "H6004", {192, 168, 1, 184}},
};

constexpr int GENERATED_THEME_COUNT = 3;
constexpr ThemeDefinition GENERATED_THEMES[GENERATED_THEME_COUNT] = {
  {"Relax", {
    {"Tower", true, 25, 255, 160, 60},
    {"Lamp", true, 25, 255, 120, 30},
  }},
  {"Focus", {
    {"Tower", true, 100, 255, 255, 255},
    {"Lamp", true, 75, 255, 255, 255},
  }},
  {"Off", {
    {"Tower", false, 1, 0, 0, 0},
    {"Lamp", false, 1, 0, 0, 0},
  }},
};
