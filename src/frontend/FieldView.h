#pragma once
#include "car.h"
#include <algorithm>

// Физика работает в постоянных координатах; масштабируется только изображение.
struct FieldView {
  static constexpr int panel = 250;
  static constexpr int width = 1000;
  static constexpr int height = 800;
  double scale, left, top;

  FieldView(int windowWidth, int windowHeight) {
    double available = std::max(1, windowWidth - panel);
    double h = std::max(1, windowHeight);
    scale = std::min(available / (width - panel), h / height);
    left = panel + (available - (width - panel) * scale) / 2;
    top = (h - height * scale) / 2;
  }
  Point screen(Point p) const {
    return {left + (p.x - panel) * scale, top + p.y * scale};
  }
  Point world(Point p) const {
    return {panel + (p.x - left) / scale, (p.y - top) / scale};
  }
};
