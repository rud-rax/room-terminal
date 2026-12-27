#pragma once
#include "button.h"

constexpr int ICON_W = 120;   // must match make_icons.py
constexpr int ICON_H = 180;

inline constexpr Button towerCard  {55,  93, 288, 297, "Tower"};
inline constexpr Button towerPlus  {55,  417, 129, 88, "+"};
inline constexpr Button towerMinus {214, 417, 129, 88, "-"};

inline constexpr Button lampCard   {382, 93, 282, 297, "Lamp"};
inline constexpr Button lampPlus   {382, 417, 129, 88, "+"};
inline constexpr Button lampMinus  {541, 417, 129, 88, "-"};

inline constexpr Button themeButton {55, 771, 609, 216, "Theme"};   // future feature
inline constexpr Button allButton   {55, 1020, 609, 215, "ALL ON/OFF"};