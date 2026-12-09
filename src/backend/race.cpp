#include "race.h"
#include <algorithm>
#include <cmath>

Brain opponentBrain(int level) {
  const auto& info = levels[validLevel(level) ? level : customLevel];
  const auto& steer = info.steering;
  const auto& speed = info.throttle;
  Brain b{};
  b.weight_left = steer[0];
  b.weight_diag_left = steer[1];
  b.weight_center = steer[2];
  b.weight_diag_right = steer[3];
  b.weight_right = steer[4];
  b.speed_weight_left = speed[0];
  b.speed_weight_diag_left = speed[1];
  b.speed_weight_center = speed[2];
  b.speed_weight_diag_right = speed[3];
  b.speed_weight_right = speed[4];
  return b;
}

// Пять расстояний нормируются и поступают в два нейрона: руль и газ.
void driveAI(Car& car, Brain& brain, const std::vector<Wall>& walls) {
  if (!car.is_alive) {
    return;
  }
  auto r = car.getSensorReadings(walls);
  for (auto& x : r) {
    x /= car.sensor_length;
  }
  car.applySteering(brain.think(r[0], r[1], r[2], r[3], r[4]));
  car.setThrottle(brain.thinkSpeed(r[0], r[1], r[2], r[3], r[4]));
  car.update(walls);
}

void Race::prepare(const Track& track, int level) {
  *this = Race{};
  if (!track.valid()) {
    return;
  }
  // Индекс 0 — игрок, индекс 1 — ИИ. Стартуем на разных сторонах дороги.
  cars.push_back(spawnCar(track, -13, 0));
  cars.push_back(spawnCar(track, 13, 0));
  cars[0].min_speed = 0;
  cars[0].max_speed = 4.2;
  cars[0].turn_speed = .06;
  cars[1].max_speed = validLevel(level) ? levels[level].opponentMaxSpeed : 3.2;
  opponent = opponentBrain(level);
  progress.resize(2);
}

void Race::start() {
  if (state == State::Ready && cars.size() == 2) {
    state = State::Countdown;
    countdown = countdownLength;
  }
}

void Race::step(const Track& track, const DriveInput& input) {
  if (!track.valid() || cars.size() != 2 || progress.size() != 2) {
    return;
  }
  if (state == State::Countdown) {
    if (--countdown <= 0) {
      state = State::Running;
    }
    return;
  }
  // В ожидании и после финиша движение запрещено.
  if (state != State::Running) {
    return;
  }
  ++ticks;
  auto& player = cars[0];
  auto before = player.position;
  player.applySteering(double(input.right) - double(input.left));
  // Газ и тормоз меняют скорость постепенно, а не мгновенно.
  if (input.down) {
    player.speed = std::max(0.0, player.speed - .15);
  } else if (input.up) {
    player.speed = std::min(player.max_speed, player.speed + .075);
  } else {
    player.speed = std::max(0.0, player.speed - .025);
  }
  if (player.speed > 0) {
    player.getSensorReadings(track.walls);
    player.update(track.walls);
  }
  progress[0].advance(before, player, track);

  auto& ai = cars[1];
  before = ai.position;
  driveAI(ai, opponent, track.walls);
  progress[1].advance(before, ai, track);

  if (!player.is_alive) {
    state = State::Lost;
    reason = Reason::Crash;
  } else if (progress[0].finished(track)) {
    state = State::Won;
    reason = Reason::PlayerFinished;
  } else if (progress[1].finished(track)) {
    state = State::Lost;
    reason = Reason::OpponentFinished;
  } else if (ticks >= limit) {
    state = State::Lost;
    reason = Reason::Timeout;
  }
  if (ended()) {
    for (auto& car : cars) {
      car.speed = 0;
    }
  }
}
