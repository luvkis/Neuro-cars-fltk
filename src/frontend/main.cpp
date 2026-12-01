#include "SimulationWindow.h"

int main() {
  SimulationWindow win(length, height, "AI Racing");
  Fl_Group *ui_panel = new Fl_Group(0, 0, 250, height);
  ui_panel->box(FL_FLAT_BOX);
  Fl_Button *start_btn = new Fl_Button(25, 50, 200, 60, "START");
  ui_panel->end();
  win.end();

  ui_panel->resizable(NULL);
  win.resizable(win);

  start_btn->callback(SimulationWindow::start_btn_cb, &win);
  win.show();
  return Fl::run();
}