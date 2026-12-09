#include "ai_brain.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

void EvolutionManager::saveBestBrain(std::string filename) {
  std::ofstream file(filename);

  if (file.is_open() && !population.empty()) {
    Brain best = population[0];

    file << best.weight_left << " " << best.weight_diag_left << " "
         << best.weight_center << " " << best.weight_diag_right << " "
         << best.weight_right << " " << best.speed_weight_left << " "
         << best.speed_weight_diag_left << " " << best.speed_weight_center
         << " " << best.speed_weight_diag_right << " "
         << best.speed_weight_right << "\n";

    file.close();
  }
}

void EvolutionManager::loadBestBrain(std::string filename) {
  std::ifstream file(filename);
  if (file.is_open() && !population.empty()) {
    file >> population[0].weight_left >> population[0].weight_diag_left >>
        population[0].weight_center >> population[0].weight_diag_right >>
        population[0].weight_right;

    if (!(file >> population[0].speed_weight_left >>
          population[0].speed_weight_diag_left >>
          population[0].speed_weight_center >>
          population[0].speed_weight_diag_right >>
          population[0].speed_weight_right)) {
      population[0].speed_weight_center = 0.5f;
    }
    file.close();
  }
}
