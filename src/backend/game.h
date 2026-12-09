#pragma once

#include "training.h"

// Связывает два независимых режима с общей трассой и вводом игрока.
class Game {
public:
  enum class Mode { Play, Training };

  Mode mode = Mode::Play;
  int level = 0;
  int population = 20;
  int simSpeed = 1;
  Track track = presetTrack(0);
  Track savedCustom;
  Race race;
  Training training;
  DriveInput input;

  Game() { race.prepare(track, level); }

  void selectMode(Mode mode);
  void selectLevel(int level);
  void clearCustom();
  bool setCustom(const std::vector<Point>& points, std::string& error);
  void start();
  void step();

  const std::vector<Car>& cars() const {
    return mode == Mode::Play ? race.cars : training.cars;
  }
  bool active() const {
    return mode == Mode::Play ? race.active() : training.running;
  }
};
