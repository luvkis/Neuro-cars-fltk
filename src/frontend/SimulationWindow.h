#pragma once

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Value_Slider.H>
#include <FL/fl_draw.H>
#include <string>
#include <vector>

#include "game.h"
#include "LevelPicker.h"
#include "FieldView.h"

// Главное окно отображает состояние Game и передаёт ему команды пользователя.
class SimulationWindow : public Fl_Double_Window {
public:
  Game game;
  static constexpr int panel = FieldView::panel;
  static constexpr int width = FieldView::width;
  static constexpr int height = FieldView::height;

  SimulationWindow();
  ~SimulationWindow() override;
  int handle(int event) override;
  void draw() override;

private:
  // FLTK владеет дочерними виджетами окна; отдельное окно удаляем сами.
  Fl_Button* playBtn = nullptr;
  Fl_Button* trainingBtn = nullptr;
  Fl_Button* startBtn = nullptr;
  Fl_Button* clearBtn = nullptr;
  Fl_Button* pauseBtn = nullptr;
  Fl_Button* nextBtn = nullptr;
  Fl_Button* saveBtn = nullptr;
  Fl_Button* loadBtn = nullptr;
  Fl_Button* levelBtn = nullptr;
  Fl_Button* nextTrackBtn = nullptr;
  Fl_Button* fullscreenBtn = nullptr;
  Fl_Box* levelLabel = nullptr;
  LevelPicker* picker = nullptr;
  Fl_Value_Slider* populationSlider = nullptr;
  Fl_Value_Slider* speedSlider = nullptr;

  bool drawing = false;
  std::vector<Point> drawingPoints;
  std::string message;

  void syncControls();
  void focusGame();
  void toggleFullscreen();
  void openLevelPicker();
  void selectMode(Game::Mode mode);
  void selectLevel(int level);
  void startGame();
  void drawCar(const Car& car, bool player, bool leader, bool finished);
  static void timer(void* data);
  static void onControl(Fl_Widget* widget, void* data);
};
