#pragma once
#include <M5Unified.h>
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
  uint16_t border = l.on ? COLOR_ON : COLOR_OFF;

  d.fillRoundRect(c.x, c.y, c.w, c.h, CARD_RADIUS, COLOR_PAGE);
  for (int t = 0; t < 4; t++) {
    d.drawRoundRect(c.x + t, c.y + t, c.w - 2 * t, c.h - 2 * t,
                    CARD_RADIUS - t, border);
  }

  int cx = c.x + c.w / 2;
  uint16_t iconColor = l.on ? COLOR_TEXT : COLOR_ICON_OFF;
  d.drawBitmap(cx - ICON_W / 2, c.y + 30, l.icon, ICON_W, ICON_H,
               iconColor, COLOR_PAGE);

  d.setTextDatum(middle_center);
  d.setTextColor(COLOR_TEXT, COLOR_PAGE);
  d.setTextSize(2);
  d.drawString(String(l.on ? l.brightness : 0) + "%", cx, c.y + c.h - 70);
  d.setTextSize(3);
  d.drawString(c.label, cx, c.y + c.h - 35);
}

inline void drawControl(const Button& b, int textSize, uint16_t fill) {
  auto& d = M5.Display;
  d.fillRoundRect(b.x, b.y, b.w, b.h, CONTROL_RADIUS, fill);
  d.setTextDatum(middle_center);
  d.setTextColor(COLOR_TEXT, fill);
  d.setTextSize(textSize);
  d.drawString(b.label, b.x + b.w / 2, b.y + b.h / 2);
}

inline void drawClock() {
  auto& d = M5.Display;
  d.fillRect(CLOCK_X, CLOCK_Y, CLOCK_W, CLOCK_H, COLOR_PAGE);
  d.setTextDatum(middle_center);
  d.setTextColor(COLOR_TEXT, COLOR_PAGE);
  d.setTextSize(CLOCK_TEXT_SIZE);
  d.drawString(clockGetText(), CLOCK_X + CLOCK_W / 2,
               CLOCK_Y + CLOCK_H / 2);
}

inline void uiDraw() {
  auto& d = M5.Display;
  d.fillScreen(COLOR_PAGE);
  drawClock();
  d.setTextDatum(middle_center);
  d.setTextColor(COLOR_TEXT, COLOR_PAGE);
  d.setTextSize(TITLE_TEXT_SIZE);
  d.drawString("Govee Lights", d.width() / 2, TITLE_Y);

  for (const Light& l : lights) {
    drawCard(l);
    drawControl(l.plus, 4, COLOR_CONTROL);
    drawControl(l.minus, 4, COLOR_CONTROL);
  }

  drawControl(themeButton, 3, COLOR_CONTROL);   // Theme: drawn, no action yet
  drawControl(allButton, 3, COLOR_ALL);
}