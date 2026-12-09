#pragma once

#include "car.h"
#include "levels.h"
#include <string>
#include <vector>

// Половина ширины дороги в координатах игрового мира.
inline constexpr double roadHalfWidth = 30.0;

struct Track {
  // Стены хранятся парами: левая и правая сторона каждого участка.
  std::vector<Wall> walls;
  std::vector<Point> centers;

  bool valid() const {
    return centers.size() >= 4 && walls.size() == centers.size() * 2;
  }

  Wall gate(size_t i) const {
    return {walls[2 * i].start, walls[2 * i + 1].start};
  }
};

Track presetTrack(int level);
// Строит замкнутую трассу по точкам, нарисованным пользователем.
Track customTrack(const std::vector<Point>& points, std::string& error);
Car spawnCar(const Track& track, double lateral, double speed);
