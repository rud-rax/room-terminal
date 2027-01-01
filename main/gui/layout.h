#pragma once
#include "button.h"

constexpr int ICON_W = 120;   // must match make_icons.py
constexpr int ICON_H = 180;

inline constexpr int HEADER_LEFT_X = 350;
inline constexpr int HEADER_X = HEADER_LEFT_X;
inline constexpr int HEADER_Y = 50;
inline constexpr int HEADER_W = 370;
inline constexpr int HEADER_H = 36;
inline constexpr int HEADER_TEXT_X = 665;
inline constexpr int HEADER_TEXT_Y = 68;
inline constexpr int HEADER_TEXT_SIZE = 3;

inline constexpr Button towerCard  {55,  93, 288, 297, "Tower"};
inline constexpr Button towerPlus  {55,  417, 129, 88, "+"};
inline constexpr Button towerMinus {214, 417, 129, 88, "-"};

inline constexpr Button lampCard   {382, 93, 282, 297, "Lamp"};
inline constexpr Button lampPlus   {382, 417, 129, 88, "+"};
inline constexpr Button lampMinus  {541, 417, 129, 88, "-"};

constexpr int SCREEN_WIDTH = 720;
constexpr int SCREEN_MARGIN = 55;
constexpr int BOTTOM_ROW_GAP = 20;
constexpr int BOTTOM_ROW_WIDTH = SCREEN_WIDTH - 2 * SCREEN_MARGIN;
constexpr int ALL_BUTTON_WIDTH = (BOTTOM_ROW_WIDTH - BOTTOM_ROW_GAP) * 2 / 3;
constexpr int THEME_BUTTON_WIDTH =
    BOTTOM_ROW_WIDTH - BOTTOM_ROW_GAP - ALL_BUTTON_WIDTH;
constexpr int BOTTOM_ROW_Y = 1020;
constexpr int BOTTOM_ROW_HEIGHT = 215;
constexpr int THEME_LABEL_TEXT_SIZE = 3;
constexpr int THEME_LABEL_MIN_TEXT_SIZE = 1;
constexpr int THEME_LABEL_PADDING = 32;
constexpr int THEME_LABEL_CHAR_WIDTH = 6;

inline constexpr Button allButton {
  SCREEN_MARGIN, BOTTOM_ROW_Y, ALL_BUTTON_WIDTH, BOTTOM_ROW_HEIGHT, "ALL ON/OFF"
};
inline constexpr Button themeButton {
  SCREEN_MARGIN + ALL_BUTTON_WIDTH + BOTTOM_ROW_GAP,
  BOTTOM_ROW_Y, THEME_BUTTON_WIDTH, BOTTOM_ROW_HEIGHT, "Theme"
};