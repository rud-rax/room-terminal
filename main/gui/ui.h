#pragma once
#include <M5Unified.h>
#include <time.h>
#include <string.h>
#include "../clock.h"
#include "../devices.h"
#include "layout.h"

inline constexpr uint16_t COLOR_PAGE     = 0x0000;  // black background
inline constexpr uint16_t COLOR_TEXT     = 0xFFFF;  // white text and icons
inline constexpr uint16_t COLOR_ICON_OFF = 0x7BEF;  // grey icon when off
inline constexpr uint16_t COLOR_ON       = 0x07E0;  // green border when on
inline constexpr uint16_t COLOR_OFF      = 0x7BEF;  // grey border when off
inline constexpr uint16_t COLOR_CONTROL  = 0x7BEF;  // +, -, and Theme buttons
inline constexpr uint16_t COLOR_ALL      = 0x001F;  // blue ALL ON/OFF button
inline constexpr int CARD_RADIUS    = 28;
inline constexpr int CONTROL_RADIUS = 24;

inline void drawCard(const Light& l) {
  auto& d = M5.Display;
  const Button& c = l.card;
  const bool isOn = l.level != Level::Off;
  uint16_t border = isOn ? COLOR_ON : COLOR_OFF;

  d.fillRoundRect(c.x, c.y, c.w, c.h, CARD_RADIUS, COLOR_PAGE);
  for (int t = 0; t < 4; t++) {
    d.drawRoundRect(c.x + t, c.y + t, c.w - 2 * t, c.h - 2 * t,
                    CARD_RADIUS - t, border);
  }

  int cx = c.x + c.w / 2;
  uint16_t iconColor = isOn ? COLOR_TEXT : COLOR_ICON_OFF;
  d.drawBitmap(cx - ICON_W / 2, c.y + 30, l.icon, ICON_W, ICON_H,
               iconColor, COLOR_PAGE);

  d.setTextDatum(middle_center);
  d.setTextColor(COLOR_TEXT, COLOR_PAGE);
  d.setTextSize(2);
  d.drawString(LevelMap::name(l.level), cx, c.y + c.h - 70);
  d.setTextSize(3);
  d.drawString(l.name, cx, c.y + c.h - 35);
}

inline void drawControl(const Button& b, int textSize, uint16_t fill) {
  auto& d = M5.Display;
  d.fillRoundRect(b.x, b.y, b.w, b.h, CONTROL_RADIUS, fill);
  d.setTextDatum(middle_center);
  d.setTextColor(COLOR_TEXT, fill);
  d.setTextSize(textSize);
  d.drawString(b.label, b.x + b.w / 2, b.y + b.h / 2);
}

inline void drawThemeControl() {
  const char* label = activeThemeName();
  int textSize = THEME_LABEL_TEXT_SIZE;
  const int availableWidth = themeButton.w - THEME_LABEL_PADDING;
  const size_t labelLength = strlen(label);

  while (textSize > THEME_LABEL_MIN_TEXT_SIZE &&
         labelLength * THEME_LABEL_CHAR_WIDTH * textSize > availableWidth) {
    --textSize;
  }

  char shortenedLabel[32];
  bool shortened = false;
  if (labelLength * THEME_LABEL_CHAR_WIDTH * textSize > availableWidth) {
    const size_t maxCharacters = availableWidth / THEME_LABEL_CHAR_WIDTH;
    const size_t visibleCharacters = maxCharacters > 3 ? maxCharacters - 3 : 0;
    snprintf(shortenedLabel, sizeof(shortenedLabel), "%.*s...",
             static_cast<int>(visibleCharacters), label);
    label = shortenedLabel;
    shortened = true;
  }

  if (textSize < THEME_LABEL_TEXT_SIZE || shortened) {
    Serial.printf("[WARN] Theme label does not fit; using text size %d%s\n",
                  textSize, shortened ? " and truncating it" : "");
  }

  Button themeControl = themeButton;
  themeControl.label = label;
  drawControl(themeControl, textSize, COLOR_CONTROL);
}

inline void formatHeaderLine(const tm* localTime, char* text, size_t textSize) {
  if (localTime == nullptr || localTime->tm_mon < 0 || localTime->tm_mon > 11 ||
      localTime->tm_wday < 0 || localTime->tm_wday > 6) {
    snprintf(text, textSize, "--");
    return;
  }

  static constexpr const char* MONTHS[] = {
      "Jan", "Feb", "Mar", "Apr", "May", "Jun",
      "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  static constexpr const char* WEEKDAYS[] = {
      "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

  int hour = localTime->tm_hour % 12;
  if (hour == 0) hour = 12;
  const char* meridiem = localTime->tm_hour < 12 ? "AM" : "PM";

  snprintf(text, textSize, "%s %d %s %d:%02d%s",
           MONTHS[localTime->tm_mon], localTime->tm_mday,
           WEEKDAYS[localTime->tm_wday], hour, localTime->tm_min,
           meridiem);
}

inline void drawHeader(const tm* localTime) {
  auto& d = M5.Display;
  char text[32];
  formatHeaderLine(localTime, text, sizeof(text));

  d.fillRect(HEADER_X, HEADER_Y, HEADER_W, HEADER_H, COLOR_PAGE);
  d.setTextDatum(middle_right);
  d.setTextColor(COLOR_TEXT, COLOR_PAGE);
  d.setTextSize(HEADER_TEXT_SIZE);
  d.drawString(text, HEADER_TEXT_X, HEADER_TEXT_Y);
}

inline void uiDraw() {
  auto& d = M5.Display;
  d.fillScreen(COLOR_PAGE);

  for (const Light& l : lights) {
    drawCard(l);
    drawControl(l.plus, 4, COLOR_CONTROL);
    drawControl(l.minus, 4, COLOR_CONTROL);
  }

  drawThemeControl();
  drawControl(allButton, 3, COLOR_ALL);
  clockDrawHeader();
}