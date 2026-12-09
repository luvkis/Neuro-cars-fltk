#pragma once
#include "levels.h"
#include <FL/Fl_Double_Window.H>
#include <array>
#include <functional>

class Fl_Button;

class LevelPicker : public Fl_Double_Window {
public:
  explicit LevelPicker(std::function<void(int)> onChoice);
  void showFor(int selected);

private:
  std::array<Fl_Button *, levels.size()> buttons{};
  Fl_Button *cancelBtn = nullptr;
  std::function<void(int)> onChoice;
  void finish(int level);
  static void onLevel(Fl_Widget *, void *);
  static void onCancel(Fl_Widget *, void *);
};
