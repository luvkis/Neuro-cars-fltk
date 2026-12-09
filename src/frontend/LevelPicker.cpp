#include "LevelPicker.h"
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/fl_draw.H>
#include <string>
#include <utility>

LevelPicker::LevelPicker(std::function<void(int)> cb)
    : Fl_Double_Window(440, 96 + int(levels.size()) * 40, "Choose track"),
      onChoice(std::move(cb)) {
  begin();
  new Fl_Box(15, 10, 410, 28, "Choose a track");
  // Список строится из каталога, поэтому порядок уровней задаётся в бэкенде.
  for (int i = 0; i < int(levels.size()); ++i) {
    auto *b = new Fl_Button(15, 45 + i * 40, 410, 34);
    std::string label = i == customLevel
                            ? "Custom track"
                            : std::to_string(i + 1) + ". " + levels[i].name +
                                  " - " + levels[i].difficulty;
    b->copy_label(label.c_str());
    b->callback(onLevel, this);
    buttons[i] = b;
  }
  cancelBtn = new Fl_Button(315, 50 + int(levels.size()) * 40, 110, 30, "Back");
  cancelBtn->callback(onCancel, this);
  end();
  set_modal();
  callback(onCancel, this);
}
void LevelPicker::showFor(int selected) {
  for (int i = 0; i < int(buttons.size()); ++i) {
    buttons[i]->color(i == selected ? fl_rgb_color(175, 215, 175)
                                    : FL_BACKGROUND_COLOR);
    buttons[i]->redraw();
  }
  show();
  if (validLevel(selected))
    buttons[selected]->take_focus();
}
void LevelPicker::finish(int level) {
  hide();
  onChoice(level);
}
void LevelPicker::onLevel(Fl_Widget *widget, void *data) {
  auto *self = static_cast<LevelPicker *>(data);
  for (int i = 0; i < int(self->buttons.size()); ++i)
    if (widget == self->buttons[i]) {
      self->finish(i);
      return;
    }
}
void LevelPicker::onCancel(Fl_Widget *, void *data) {
  static_cast<LevelPicker *>(data)->finish(-1);
}
