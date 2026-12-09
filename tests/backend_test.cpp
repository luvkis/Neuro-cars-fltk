// Проверки должны работать и при сборке Release.
#ifdef NDEBUG
#undef NDEBUG
#endif

#include "game.h"
#include <cassert>
#include <cmath>
#include <iostream>

void testCar() {
  Car car(0, 0, 0, 2);
  car.update({});
  assert(car.position.x == 2);
  assert(car.position.y == 0);

  // Вертикальная стена пересекает путь машины в точке (3, 0).
  car.update({{{3, -5}, {3, 5}}});
  assert(!car.is_alive);
  assert(car.position.x == 3);
}

void testBrain() {
  Brain brain{};
  brain.weight_center = 1;
  // При единственном ненулевом входе результат равен tanh(1).
  assert(std::abs(brain.think(0, 0, 1, 0, 0) - std::tanh(1.0)) < 1e-6);
}

void testRace() {
  Game game;
  for (int level = 0; level < customLevel; ++level) {
    game.selectLevel(level);
    assert(game.track.valid());
    assert(game.cars().size() == 2);
    game.start();

    // Игрок стоит на старте, ИИ должен закончить круг сам.
    for (int i = 0; i < Race::countdownLength + Race::limit &&
                    !game.race.ended(); ++i) {
      game.step();
    }
    assert(game.race.state == Race::State::Lost);
    assert(game.race.reason == Race::Reason::OpponentFinished);
    assert(game.race.progress[1].finished(game.track));

    // После финиша время и положение машин больше не меняются.
    int ticks = game.race.ticks;
    Point position = game.cars()[1].position;
    game.step();
    assert(game.race.ticks == ticks);
    assert(game.cars()[1].position.x == position.x);
    assert(game.cars()[1].position.y == position.y);
  }
}

void testEvolution() {
  Game game;
  game.selectMode(Game::Mode::Training);
  game.population = 10;
  game.start();
  assert(game.training.running);
  assert(game.cars().size() == 10);
  assert(game.training.manager.population.size() == 10);

  // Создаём следующее поколение и проверяем размер популяции.
  int generation = game.training.manager.current_generation;
  game.training.next(game.track);
  assert(game.training.manager.current_generation == generation + 1);
  assert(game.cars().size() == 10);
}

int main() {
  testCar();
  testBrain();
  testRace();
  testEvolution();
  std::cout << "All backend tests passed\n";
}
