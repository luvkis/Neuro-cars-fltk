#pragma once

#include "ai_brain.h"
#include "race_progress.h"

// Состояние клавиш, а не события конкретной графической библиотеки.
struct DriveInput {
  bool left = false;
  bool right = false;
  bool up = false;
  bool down = false;
};

Brain opponentBrain(int level);
void driveAI(Car& car, Brain& brain, const std::vector<Wall>& walls);

// Гонка на один круг. После Won или Lost симуляция не обновляет машины.
class Race {
public:
  enum class State { Ready, Countdown, Running, Won, Lost };
  enum class Reason { None, PlayerFinished, OpponentFinished, Crash, Timeout };

  static constexpr int limit = 60 * 120;
  static constexpr int countdownLength = 180;
  State state = State::Ready;
  Reason reason = Reason::None;
  int ticks = 0;
  int countdown = 0;
  std::vector<Car> cars;
  std::vector<LapProgress> progress;
  Brain opponent{};

  void prepare(const Track& track, int level);
  void start();
  void step(const Track& track, const DriveInput& input);
  bool active() const {
    return state == State::Countdown || state == State::Running;
  }
  bool ended() const {
    return state == State::Won || state == State::Lost;
  }
};
