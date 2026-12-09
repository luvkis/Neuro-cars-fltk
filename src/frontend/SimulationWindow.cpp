#include "SimulationWindow.h"

SimulationWindow::SimulationWindow()
    : Fl_Double_Window(width, 680, "Neuro Racing") {
  color(FL_BACKGROUND_COLOR);
  begin();
  // Все обычные кнопки используют общий обработчик onControl.
  auto button = [&](int x, int y, int w, int h, const char *text) {
    auto *b = new Fl_Button(x, y, w, h, text);
    b->labelsize(13);
    b->callback(onControl, this);
    return b;
  };
  auto *title = new Fl_Box(15, 8, 220, 26, "Neuro Racing");
  title->labelfont(FL_HELVETICA_BOLD);
  title->labelsize(19);
  playBtn = button(15, 40, 105, 30, "Play");
  trainingBtn = button(125, 40, 110, 30, "AI Training");
  fullscreenBtn = button(15, 78, 220, 27, "Full screen (F11)");
  levelLabel = new Fl_Box(15, 110, 220, 20);
  levelLabel->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
  levelLabel->labelsize(12);
  levelBtn = button(15, 133, 220, 30, "Choose track");
  startBtn = button(15, 172, 220, 32, "Start race");
  clearBtn = button(15, 213, 220, 27, "Clear custom track");
  nextTrackBtn = button(15, 213, 220, 27, "Next level");
  pauseBtn = button(15, 250, 105, 27, "Pause");
  nextBtn = button(125, 250, 110, 27, "Next gen");
  saveBtn = button(15, 286, 105, 27, "Save brain");
  loadBtn = button(125, 286, 110, 27, "Load brain");
  auto slider = [&](int y, const char *text, int lo, int hi, int value) {
    auto *s = new Fl_Value_Slider(15, y, 220, 24, text);
    s->type(FL_HOR_NICE_SLIDER);
    s->align(FL_ALIGN_TOP_LEFT);
    s->bounds(lo, hi);
    s->step(1);
    s->value(value);
    s->callback(onControl, this);
    return s;
  };
  populationSlider = slider(339, "Population (next start)", 5, 100, 20);
  speedSlider = slider(389, "Simulation speed", 1, 10, 1);
  // При изменении размера окна растягиваем поле, а не кнопки панели.
  auto *field = new Fl_Box(panel, h() - 1, w() - panel, 1);
  field->box(FL_NO_BOX);
  end();
  resizable(field);
  size_range(640, 640);
  syncControls();
  Fl::add_timeout(1.0 / 60, timer, this);
}

SimulationWindow::~SimulationWindow() {
  Fl::remove_timeout(timer, this);
  delete picker;
}

// Один вызов каждые 1/60 секунды; меню выбора ставит игру на паузу.
void SimulationWindow::timer(void *data) {
  auto &window = *static_cast<SimulationWindow *>(data);
  if (!window.picker || !window.picker->shown()) {
    auto old = window.game.race.state;
    window.game.step();
    if (old != window.game.race.state) {
      window.syncControls();
    } else {
      window.redraw();
    }
  }
  Fl::repeat_timeout(1.0 / 60, timer, data);
}
