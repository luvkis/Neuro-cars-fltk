#include "track.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr double pi = 3.141592653589793;

double distance(Point a, Point b) { return std::hypot(a.x - b.x, a.y - b.y); }

// Единичная нормаль к отрезку: нужна для построения краёв дороги.
Point normal(Point a, Point b) {
  const double length = distance(a, b);
  return {-(b.y - a.y) / length, (b.x - a.x) / length};
}

double cross(Point a, Point b, Point c) {
  return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

bool onSegment(Point a, Point b, Point c) {
  constexpr double eps = 1e-7;
  return std::abs(cross(a, b, c)) < eps && c.x >= std::min(a.x, b.x) - eps &&
         c.x <= std::max(a.x, b.x) + eps && c.y >= std::min(a.y, b.y) - eps &&
         c.y <= std::max(a.y, b.y) + eps;
}

bool intersects(Wall a, Wall b) {
  const double x = cross(a.start, a.end, b.start);
  const double y = cross(a.start, a.end, b.end);
  const double z = cross(b.start, b.end, a.start);
  const double w = cross(b.start, b.end, a.end);
  return (x * y < 0 && z * w < 0) || onSegment(a.start, a.end, b.start) ||
         onSegment(a.start, a.end, b.end) ||
         onSegment(b.start, b.end, a.start) || onSegment(b.start, b.end, a.end);
}

// Из центральной линии получаем два замкнутых края дороги.
Track makeTrack(const std::vector<Point> &points) {
  Track track;
  track.centers = points;
  const size_t n = points.size();
  std::vector<Point> left, right;
  for (size_t i = 0; i < n; ++i) {
    Point a = points[(i + n - 1) % n];
    Point b = points[(i + 1) % n];
    if (distance(a, b) < 1e-6) {
      return {};
    }
    Point v = normal(a, b);
    left.push_back(
        {points[i].x + v.x * roadHalfWidth, points[i].y + v.y * roadHalfWidth});
    right.push_back(
        {points[i].x - v.x * roadHalfWidth, points[i].y - v.y * roadHalfWidth});
  }
  for (size_t i = 0; i < n; ++i) {
    const size_t j = (i + 1) % n;
    track.walls.push_back({left[i], left[j]});
    track.walls.push_back({right[i], right[j]});
  }
  return track;
}

// Усреднение соседних точек сглаживает резкие углы замкнутого контура.
void smooth(std::vector<Point> &points, int passes) {
  const size_t n = points.size();
  for (int pass = 0; pass < passes; ++pass) {
    const auto old = points;
    for (size_t i = 0; i < n; ++i) {
      Point a = old[(i + n - 1) % n];
      Point b = old[i];
      Point c = old[(i + 1) % n];
      points[i] = {(a.x + 2 * b.x + c.x) / 4, (a.y + 2 * b.y + c.y) / 4};
    }
  }
}

// Интерполяция Катмулла — Рома: плавная кривая через заданные точки.
double interpolate(double a, double b, double c, double d, double t) {
  const double t2 = t * t;
  const double t3 = t2 * t;
  return .5 * (2 * b + (-a + c) * t + (2 * a - 5 * b + 4 * c - d) * t2 +
               (-a + 3 * b - 3 * c + d) * t3);
}

std::vector<Point> complexLoop(int level) {
  std::vector<Point> control;
  if (level == 2) {
    control = {{870, 400}, {875, 600}, {770, 685}, {625, 620}, {480, 680},
               {365, 590}, {370, 400}, {450, 300}, {535, 370}, {625, 255},
               {715, 330}, {800, 240}, {875, 280}};
  } else {
    control = {{865, 400}, {865, 610}, {750, 680}, {650, 600}, {650, 445},
               {550, 400}, {465, 485}, {465, 600}, {365, 590}, {355, 360},
               {425, 195}, {600, 150}, {785, 200}, {865, 280}};
  }
  std::vector<Point> points;
  const size_t n = control.size();
  for (size_t i = 0; i < n; ++i) {
    Point a = control[(i + n - 1) % n];
    Point b = control[i];
    Point c = control[(i + 1) % n];
    Point d = control[(i + 2) % n];
    for (int j = 0; j < 5; ++j) {
      const double t = j / 5.0;
      points.push_back({interpolate(a.x, b.x, c.x, d.x, t),
                        interpolate(a.y, b.y, c.y, d.y, t)});
    }
  }
  smooth(points, 7);
  return points;
}

// Проверяем не только пересечения стен, но и пересечения контрольных линий.
bool overlaps(const Track &track) {
  const size_t n = track.centers.size();
  for (size_t i = 0; i < track.walls.size(); ++i) {
    for (size_t k = i + 1; k < track.walls.size(); ++k) {
      const size_t a = i / 2, b = k / 2;
      if (i % 2 == k % 2 && (b == a + 1 || (a == 0 && b + 1 == n))) {
        continue;
      }
      if (intersects(track.walls[i], track.walls[k])) {
        return true;
      }
    }
  }
  for (size_t i = 0; i < n; ++i) {
    for (size_t k = 0; k < track.walls.size(); ++k) {
      const size_t a = k / 2;
      if (a == i || (a + 1) % n == i) {
        continue;
      }
      if (intersects(track.gate(i), track.walls[k])) {
        return true;
      }
    }
  }
  return false;
}
} // namespace

Track presetTrack(int level) {
  if (!validLevel(level) || level == customLevel) {
    return {};
  }
  if (level >= 2) {
    return makeTrack(complexLoop(level));
  }
  // Две простые трассы задаются параметрическими уравнениями.
  std::vector<Point> points;
  constexpr int n = 48;
  for (int i = 0; i < n; ++i) {
    const double t = 2 * pi * i / n;
    double x = 245 * std::cos(t);
    double y = 245 * std::sin(t);
    if (level == 1) {
      y += 35 * std::sin(2 * t);
    }
    points.push_back({625 + x, 400 + y});
  }
  return makeTrack(points);
}

Track customTrack(const std::vector<Point> &raw, std::string &error) {
  error.clear();
  if (raw.size() < 8) {
    error = "Draw a longer loop. It closes automatically.";
    return {};
  }
  std::vector<Point> points;
  for (Point a : raw) {
    if (!std::isfinite(a.x) || !std::isfinite(a.y)) {
      error = "Invalid point.";
      return {};
    }
    if (points.empty() || distance(points.back(), a) > 1) {
      points.push_back(a);
    }
  }
  if (points.size() < 8) {
    error = "Draw a larger loop.";
    return {};
  }
  // Последняя точка соединяется с первой автоматически.
  if (distance(points.front(), points.back()) < 12) {
    points.pop_back();
  }
  double total = 0;
  std::vector<double> lengths;
  for (size_t i = 0; i < points.size(); ++i) {
    total += distance(points[i], points[(i + 1) % points.size()]);
    lengths.push_back(total);
  }
  if (total < 350) {
    error = "The loop is too small.";
    return {};
  }
  // Расставляем новые точки через одинаковые интервалы вдоль контура.
  const int n = std::clamp(int(std::round(total / 27)), 16, 240);
  std::vector<Point> resampled;
  size_t j = 0;
  for (int i = 0; i < n; ++i) {
    const double at = total * i / n;
    while (j + 1 < lengths.size() && at > lengths[j]) {
      ++j;
    }
    const double from = j ? lengths[j - 1] : 0;
    const double t = (at - from) / (lengths[j] - from);
    Point a = points[j], b = points[(j + 1) % points.size()];
    resampled.push_back({a.x + t * (b.x - a.x), a.y + t * (b.y - a.y)});
  }
  smooth(resampled, 4);
  // Скалярное произведение позволяет отсеять слишком острые углы.
  for (int i = 0; i < n; ++i) {
    Point a = resampled[(i + n - 1) % n];
    Point b = resampled[i];
    Point c = resampled[(i + 1) % n];
    const double d = distance(a, b) * distance(b, c);
    if (d < 1 ||
        ((b.x - a.x) * (c.x - b.x) + (b.y - a.y) * (c.y - b.y)) / d < .35) {
      error = "Use wider, smoother turns.";
      return {};
    }
  }
  Track track = makeTrack(resampled);
  if (!track.valid()) {
    error = "Invalid track shape.";
    return {};
  }
  for (const auto &wall : track.walls) {
    if (wall.start.x < 257 || wall.start.x > 993 || wall.start.y < 7 ||
        wall.start.y > 793) {
      error = "Keep the road inside the field.";
      return {};
    }
  }
  if (overlaps(track)) {
    error = "Roads overlap. Draw a wider loop.";
    return {};
  }
  return track;
}

// Смещение поперёк дороги позволяет поставить две машины рядом на старте.
Car spawnCar(const Track &track, double lateral, double speed) {
  Point a = track.centers[0], b = track.centers[1];
  const double angle = std::atan2(b.y - a.y, b.x - a.x);
  return Car(a.x + 2 * std::cos(angle) - lateral * std::sin(angle),
             a.y + 2 * std::sin(angle) + lateral * std::cos(angle), angle,
             speed);
}
