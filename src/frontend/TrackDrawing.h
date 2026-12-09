#pragma once

#include "car.h"
#include <cmath>
#include <vector>

namespace trackDrawing {
// Радиус магнита в координатах мира, не зависит от размера окна.
inline constexpr double snapRadius = 48.0;
inline constexpr double pointSpacing = 5.0;
inline constexpr double minLoopLength = 350.0;

inline double pointDistance(Point a, Point b) {
  return std::hypot(a.x - b.x, a.y - b.y);
}

inline bool closed(const std::vector<Point> &points) {
  return points.size() >= 8 &&
         pointDistance(points.front(), points.back()) == 0;
}

// Магнит включается только после достаточно длинного пути и ухода от начала.
// После замыкания лишние движения мыши не портят готовый контур.
inline void append(std::vector<Point> &points, Point p, bool release = false) {
  if (points.empty() || closed(points)) {
    return;
  }
  if (points.size() >= 8 && pointDistance(points.front(), p) <= snapRadius) {
    double length = 0;
    bool leftStart = false;
    for (size_t i = 1; i < points.size(); ++i) {
      length += pointDistance(points[i - 1], points[i]);
      leftStart = leftStart ||
                  pointDistance(points.front(), points[i]) > 2 * snapRadius;
    }
    if (leftStart && length + pointDistance(points.back(), points.front()) >=
                         minLoopLength) {
      points.push_back(points.front());
      return;
    }
  }
  // Не считаем случайное возвращение к началу готовым коротким контуром.
  if (pointDistance(points.front(), p) < 1e-8) {
    return;
  }
  // При отпускании сохраняем и короткий последний участок.
  const double spacing = release ? 1.0 : pointSpacing;
  if (pointDistance(points.back(), p) >= spacing) {
    points.push_back(p);
  }
}
} // namespace trackDrawing
