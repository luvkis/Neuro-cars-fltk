#pragma once

#include "track.h"
#include <cmath>

// Круг засчитывается только после пересечения всех контрольных линий по
// порядку.
struct LapProgress {
  size_t next = 1;
  size_t passed = 0;

  bool finished(const Track &track) const {
    return track.valid() && passed >= track.centers.size();
  }

  bool advance(Point before, Car &car, const Track &track) {
    if (!car.is_alive || !track.valid() || finished(track)) {
      return false;
    }
    const auto gate = track.gate(next);
    const auto previous =
        track.centers[(next + track.centers.size() - 1) % track.centers.size()];
    // Знак векторного произведения показывает сторону от контрольной линии.
    auto side = [&](Point a) {
      return (gate.end.x - gate.start.x) * (a.y - gate.start.y) -
             (gate.end.y - gate.start.y) * (a.x - gate.start.x);
    };
    const double s0 = side(before), s1 = side(car.position),
                 prev = side(previous);
    if (std::abs(prev) < 1e-8 || s0 * prev <= 0 || s1 * prev > 0) {
      return false;
    }
    // Находим пересечение отрезка движения с контрольной линией.
    const double t = s0 / (s0 - s1);
    Point hit{before.x + t * (car.position.x - before.x),
              before.y + t * (car.position.y - before.y)};
    const double dx = gate.end.x - gate.start.x, dy = gate.end.y - gate.start.y;
    const double u =
        ((hit.x - gate.start.x) * dx + (hit.y - gate.start.y) * dy) /
        (dx * dx + dy * dy);
    if (u < 0 || u > 1) {
      return false;
    }
    ++passed;
    next = (next + 1) % track.centers.size();
    return true;
  }
};
