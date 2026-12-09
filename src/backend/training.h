#pragma once

#include "race.h"

// Каждой машинке соответствует мозг с таким же индексом в population.
class Training {
public:
  static constexpr int limit = 60 * 60;
  EvolutionManager manager;
  std::vector<Car> cars;
  std::vector<LapProgress> progress;
  int ticks = 0;
  int lastFinished = 0;
  bool running = false;

  void start(const Track &track, int count);
  void spawn(const Track &track);
  void step(const Track &track);
  void next(const Track &track);
  int finished(const Track &track) const;
  bool save(const std::string &filename) const;
  bool load(const Track &track, int count, const std::string &filename);
};
