#pragma once
#include <M5Unified.h>
#include "../devices.h"
#include "layout.h"

inline constexpr uint16_t COLOR_PAGE     = 0xFFFF;  // white
inline constexpr uint16_t COLOR_CARD     = 0xCE9B;  // light grey
inline constexpr uint16_t COLOR_TEXT     = 0x0000;  // black
inline constexpr uint16_t COLOR_ICON_OFF = 0x7BEF;  // mid grey
inline constexpr uint16_t COLOR_ON       = 0x07E0;  // green border
inline constexpr int CARD_RADIUS    = 28;
inline constexpr int CONTROL_RADIUS = 24;

inline void drawCard(const Light& l) {
  auto& d = M5.Display;
  const Button& c = l.card;

  d.fillRoundRect(c.x, c.y, c.w, c.h, CARD_RADIUS, COLOR_CARD);
  if (l.on) {
    for (int t = 0; t < 6; t++) {
      d.drawRoundRect(c.x + t, c.y + t, c.w - 2 * t, c.h - 2 * t,
                      CARD_RADIUS - t, COLOR_ON);
    }
  }

  int cx = c.x + c.w / 2;
  uint16_t iconColor = l.on ? COLOR_TEXT : COLOR_ICON_OFF;
  d.drawBitmap(cx - ICON_W / 2, c.y + 30, l.icon, ICON_W, ICON_H,
               iconColor, COLOR_CARD);

  d.setTextDatum(middle_center);
  d.setTextColor(COLOR_TEXT, COLOR_CARD);
  d.setTextSize(2);
  d.drawString(String(l.brightness) + "%", cx, c.y + c.h - 70);
  d.setTextSize(3);
  d.drawString(c.label, cx, c.y + c.h - 35);
}

inline void drawControl(const Button& b, int textSize) {
  auto& d = M5.Display;
  d.fillRoundRect(b.x, b.y, b.w, b.h, CONTROL_RADIUS, COLOR_CARD);
  d.setTextDatum(middle_center);
  d.setTextColor(COLOR_TEXT, COLOR_CARD);
  d.setTextSize(textSize);
  d.drawString(b.label, b.x + b.w / 2, b.y + b.h / 2);
}

inline void uiDraw() {
  auto& d = M5.Display;
  d.fillScreen(COLOR_PAGE);

  for (const Light& l : lights) {
    drawCard(l);
    drawControl(l.plus, 4);
    drawControl(l.minus, 4);
  }

  drawControl(themeButton, 3);   // Theme: drawn, no action yet
  drawControl(allButton, 3);
}