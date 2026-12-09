#include "game.h"
#include <utility>

void Game::selectMode(Mode newMode) {
  if (newMode == mode) {
    return;
  }
  mode = newMode;
  input = {};
  // При переходе в гонку сохраняем популяцию, но останавливаем обучение.
  training.running = false;
  race.prepare(track, level);
}

void Game::selectLevel(int newLevel) {
  if (!validLevel(newLevel)) {
    return;
  }
  level = newLevel;
  input = {};
  training = Training{};
  track = level == customLevel ? savedCustom : presetTrack(level);
  race.prepare(track, level);
}

void Game::clearCustom() {
  savedCustom = {};
  if (level == customLevel) {
    selectLevel(customLevel);
  }
}

bool Game::setCustom(const std::vector<Point>& points, std::string& error) {
  if (level != customLevel || active()) {
    error = "Stop the race or training before drawing.";
    return false;
  }
  auto newTrack = customTrack(points, error);
  if (!newTrack.valid()) {
    return false;
  }
  track = std::move(newTrack);
  savedCustom = track;
  input = {};
  training = Training{};
  race.prepare(track, level);
  return true;
}

void Game::start() {
  if (!track.valid()) {
    return;
  }
  input = {};
  if (mode == Mode::Play) {
    race.prepare(track, level);
    race.start();
  } else {
    training.start(track, population);
  }
}

void Game::step() {
  if (mode == Mode::Play) {
    race.step(track, input);
  } else {
    for (int i = 0; i < simSpeed; ++i) {
      training.step(track);
    }
  }
}
