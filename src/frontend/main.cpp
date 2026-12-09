#include "SimulationWindow.h"
#include <cstdlib>
#include <ctime>

int main() {
  std::srand(static_cast<unsigned>(std::time(nullptr)));
  SimulationWindow win;
  win.show();
  return Fl::run();
}
