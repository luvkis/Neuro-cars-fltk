#include "SimulationWindow.h"

#include <FL/Fl_Group.H>
#include <cmath>
#include <initializer_list>

void SimulationWindow::focusGame() {
  take_focus();
  Fl::focus(this);
}

// Показываем только те элементы панели, которые нужны текущему режиму.
void SimulationWindow::syncControls() {
  const bool play = game.mode == Game::Mode::Play;
  playBtn->color(play ? fl_rgb_color(175, 215, 175) : FL_BACKGROUND_COLOR);
  trainingBtn->color(!play ? fl_rgb_color(175, 215, 175) : FL_BACKGROUND_COLOR);
  startBtn->label(play ? "Start / restart race" : "Start new training");
  for (Fl_Widget *widget :
       {static_cast<Fl_Widget *>(pauseBtn), static_cast<Fl_Widget *>(nextBtn),
        static_cast<Fl_Widget *>(saveBtn), static_cast<Fl_Widget *>(loadBtn),
        static_cast<Fl_Widget *>(populationSlider),
        static_cast<Fl_Widget *>(speedSlider)}) {
    if (play) {
      widget->hide();
    } else {
      widget->show();
    }
  }
  std::string label = game.level == customLevel
                          ? "Custom circuit"
                          : "Level " + std::to_string(game.level + 1) + " / " +
                                std::to_string(customLevel) + "  |  " +
                                levels[game.level].difficulty;
  levelLabel->copy_label(label.c_str());
  std::string buttonLabel = std::string(levels[game.level].name) + "  >";
  levelBtn->copy_label(buttonLabel.c_str());
  if (game.level == customLevel) {
    clearBtn->show();
  } else {
    clearBtn->hide();
  }
  if (play && game.race.state == Race::State::Won &&
      game.level < customLevel - 1) {
    nextTrackBtn->show();
  } else {
    nextTrackBtn->hide();
  }
  pauseBtn->label(game.training.running ? "Pause" : "Resume");
  redraw();
}

void SimulationWindow::toggleFullscreen() {
  game.input = {};
  drawing = false;
  drawingPoints.clear();
  if (fullscreen_active()) {
    fullscreen_off();
  } else {
    fullscreen();
  }
  focusGame();
  redraw();
}

void SimulationWindow::openLevelPicker() {
  game.input = {};
  drawing = false;
  drawingPoints.clear();
  if (!picker) {
    // Создаём независимое окно, а не дочерний виджет главного окна.
    auto *previous = Fl_Group::current();
    Fl_Group::current(nullptr);
    picker = new LevelPicker([this](int level) {
      if (validLevel(level) && level != game.level) {
        selectLevel(level);
      } else {
        syncControls();
        focusGame();
      }
    });
    Fl_Group::current(previous);
  }
  picker->position(x() + (w() - picker->w()) / 2,
                   y() + (h() - picker->h()) / 2);
  picker->showFor(game.level);
}

void SimulationWindow::selectMode(Game::Mode mode) {
  drawing = false;
  drawingPoints.clear();
  message.clear();
  game.selectMode(mode);
  syncControls();
  focusGame();
}

void SimulationWindow::selectLevel(int level) {
  drawing = false;
  drawingPoints.clear();
  message.clear();
  game.selectLevel(level);
  syncControls();
  focusGame();
}

void SimulationWindow::startGame() {
  if (!game.track.valid()) {
    message = "Draw your track first. It closes automatically.";
    redraw();
    return;
  }
  drawing = false;
  drawingPoints.clear();
  message.clear();
  game.start();
  syncControls();
  focusGame();
}

// Общий обработчик кнопок. Игровые правила находятся в Game, Race и Training.
void SimulationWindow::onControl(Fl_Widget *widget, void *data) {
  auto &w = *static_cast<SimulationWindow *>(data);
  auto &g = w.game;
  if (widget == w.playBtn) {
    w.selectMode(Game::Mode::Play);
  } else if (widget == w.trainingBtn) {
    w.selectMode(Game::Mode::Training);
  } else if (widget == w.fullscreenBtn) {
    w.toggleFullscreen();
  } else if (widget == w.levelBtn) {
    w.openLevelPicker();
  } else if (widget == w.startBtn) {
    w.startGame();
  } else if (widget == w.clearBtn) {
    g.clearCustom();
    w.drawing = false;
    w.drawingPoints.clear();
    w.message = "Draw a new track.";
    w.syncControls();
    w.focusGame();
  } else if (widget == w.nextTrackBtn) {
    if (g.level < customLevel - 1 && g.race.state == Race::State::Won) {
      w.selectLevel(g.level + 1);
    }
  } else if (widget == w.populationSlider) {
    g.population = int(w.populationSlider->value());
  } else if (widget == w.speedSlider) {
    g.simSpeed = int(w.speedSlider->value());
  } else if (widget == w.pauseBtn) {
    if (!g.training.cars.empty()) {
      g.training.running = !g.training.running;
    }
    w.syncControls();
  } else if (widget == w.nextBtn) {
    g.training.next(g.track);
    w.redraw();
  } else if (widget == w.saveBtn) {
    w.message = g.training.save("best_brain.txt") ? "Brain saved."
                                                  : "Train a population first.";
    w.redraw();
  } else if (widget == w.loadBtn) {
    w.message = g.training.load(g.track, g.population, "best_brain.txt")
                    ? "Brain loaded."
                    : "No valid brain file or track.";
    w.syncControls();
  }
}
