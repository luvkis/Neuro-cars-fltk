#include "ai_brain.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

// Начальная популяция получает случайные веса.
void EvolutionManager::init(int population_size) {
  population.clear();

  for (int i = 0; i < population_size; ++i) {
    Brain intermediate;
    intermediate.weight_left = randomFloat(1.0f);
    intermediate.weight_diag_left = randomFloat(1.0f);
    intermediate.weight_center = randomFloat(1.0f);
    intermediate.weight_diag_right = randomFloat(1.0f);
    intermediate.weight_right = randomFloat(1.0f);

    intermediate.speed_weight_left = randomFloat(1.0f);
    intermediate.speed_weight_diag_left = randomFloat(1.0f);
    intermediate.speed_weight_center = randomFloat(1.0f);
    intermediate.speed_weight_diag_right = randomFloat(1.0f);
    intermediate.speed_weight_right = randomFloat(1.0f);

    population.push_back(intermediate);
  }

  alive_cars_count = population_size;
}

void EvolutionManager::breedNextGeneration() {
  // Сортируем мозги от лучшего результата к худшему.
  std::sort(
      population.begin(), population.end(),
      [](const Brain &a, const Brain &b) { return a.fitness > b.fitness; });

  // Элиту переносим без мутаций, остальных создаём из лучших родителей.
  std::vector<Brain> new_population;
  int elite_count =
      std::min(5, std::max(1, static_cast<int>(population.size()) / 2));
  for (int i = 0; i < elite_count && i < static_cast<int>(population.size());
       ++i) {
    new_population.push_back(population[i]);
  }
  for (size_t i = new_population.size(); i < population.size(); i++) {

    Brain owner_1 = population[rand() % elite_count];
    Brain owner_2 = population[rand() % elite_count];

    Brain new_car = owner_1.crossover(owner_2);
    new_car.mutate(0.1f);
    new_car.fitness = 0.0f;

    new_population.push_back(new_car);
  }
  population = new_population;
  alive_cars_count = static_cast<int>(population.size());
  ++current_generation;
}

Brain &EvolutionManager::getBrain(int index) { return population[index]; }

void EvolutionManager::carCrashed() {
  --alive_cars_count;
  if (alive_cars_count <= 0) {
    breedNextGeneration();
  }
}
