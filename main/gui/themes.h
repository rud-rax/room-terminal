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
  uint8_t level;
  uint8_t red;
  uint8_t green;
  uint8_t blue;
};

struct ThemeDefinition {
  const char* name;
  ThemeLightSetting lights[GENERATED_LIGHT_COUNT];
};

constexpr GeneratedLightConfig GENERATED_LIGHTS[GENERATED_LIGHT_COUNT] = {
  {"Tower", "H6004", {192, 168, 1, 184}},
  {"Lamp", "H6004", {192, 168, 1, 185}},
};

constexpr int GENERATED_THEME_COUNT = 3;
constexpr ThemeDefinition GENERATED_THEMES[GENERATED_THEME_COUNT] = {
  {"Relax", {
    {"Tower", 1, 255, 160, 60},
    {"Lamp", 1, 255, 120, 30},
  }},
  {"Focus", {
    {"Tower", 4, 255, 255, 255},
    {"Lamp", 3, 255, 255, 255},
  }},
  {"GTA6", {
    {"Tower", 2, 255, 107, 0},
    {"Lamp", 2, 138, 43, 226},
  }},
};
