#pragma once

struct Button {
  int x, y, w, h;
  const char* label;

  bool contains(int tx, int ty) const {
    return tx >= x && tx <= x + w && ty >= y && ty <= y + h;
  }
};