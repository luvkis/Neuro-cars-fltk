#include "training.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

void Training::start(const Track &track, int count) {
  if (!track.valid()) {
    return;
  }
  *this = Training{};
  manager.init(std::clamp(count, 5, 100));
  spawn(track);
  running = true;
}

void Training::spawn(const Track &track) {
  cars.clear();
  progress.clear();
  ticks = 0;
  for (auto &b : manager.population) {
    b.fitness = 0;
    cars.push_back(spawnCar(track, double(rand() % 21 - 10), 2.5));
  }
  progress.resize(cars.size());
  manager.alive_cars_count = int(cars.size());
}

int Training::finished(const Track &track) const {
  return int(
      std::count_if(progress.begin(), progress.end(),
                    [&](const LapProgress &p) { return p.finished(track); }));
}

void Training::next(const Track &track) {
  if (cars.empty() || !track.valid()) {
    return;
  }
  lastFinished = finished(track);
  manager.breedNextGeneration();
  spawn(track);
}

void Training::step(const Track &track) {
  if (!running || !track.valid() || cars.size() != manager.population.size()) {
    return;
  }
  ++ticks;
  int active = 0;
  for (size_t i = 0; i < cars.size(); ++i) {
    auto &car = cars[i];
    // Финишировавшие и разбившиеся машины ждут следующего поколения.
    if (!car.is_alive || progress[i].finished(track)) {
      continue;
    }
    auto before = car.position;
    driveAI(car, manager.population[i], track.walls);
    if (progress[i].advance(before, car, track)) {
      car.score += 25;
      if (progress[i].finished(track)) {
        // Большой бонус за финиш; чем быстрее круг, тем больше бонус.
        car.score += 10000 + limit - ticks;
        car.speed = 0;
      }
    }
    // Баллы машины используются при отборе её мозга.
    manager.population[i].fitness = float(car.score);
    if (car.is_alive && !progress[i].finished(track)) {
      ++active;
    }
  }
  manager.alive_cars_count = active;
  if (!active || ticks >= limit) {
    next(track);
  }
}

bool Training::save(const std::string &filename) const {
  if (manager.population.empty()) {
    return false;
  }
  const auto &b = *std::max_element(
      manager.population.begin(), manager.population.end(),
      [](const Brain &a, const Brain &b) { return a.fitness < b.fitness; });
  std::ofstream f(filename);
  f << b.weight_left << ' ' << b.weight_diag_left << ' ' << b.weight_center
    << ' ' << b.weight_diag_right << ' ' << b.weight_right << ' '
    << b.speed_weight_left << ' ' << b.speed_weight_diag_left << ' '
    << b.speed_weight_center << ' ' << b.speed_weight_diag_right << ' '
    << b.speed_weight_right << '\n';
  f.close();
  return bool(f);
}

bool Training::load(const Track &track, int count,
                    const std::string &filename) {
  if (!track.valid()) {
    return false;
  }
  std::ifstream f(filename);
  Brain best{};
  if (!(f >> best.weight_left >> best.weight_diag_left >> best.weight_center >>
        best.weight_diag_right >> best.weight_right >> best.speed_weight_left >>
        best.speed_weight_diag_left >> best.speed_weight_center >>
        best.speed_weight_diag_right >> best.speed_weight_right)) {
    return false;
  }
  for (float x :
       {best.weight_left, best.weight_diag_left, best.weight_center,
        best.weight_diag_right, best.weight_right, best.speed_weight_left,
        best.speed_weight_diag_left, best.speed_weight_center,
        best.speed_weight_diag_right, best.speed_weight_right}) {
    if (!std::isfinite(x)) {
      return false;
    }
  }
  start(track, count);
  manager.population[0] = best;
  for (size_t i = 1; i < manager.population.size(); ++i) {
    manager.population[i] = best;
    manager.population[i].mutate(.15f);
  }
  return true;
}
