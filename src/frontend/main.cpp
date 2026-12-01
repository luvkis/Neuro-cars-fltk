#include "SimulationWindow.h"

int main() {
  Fl::scheme("gtk+");

  SimulationWindow win(length, height, "AI Racing Simulation");

  Fl_Group *ui_panel = new Fl_Group(0, 0, len_work_zone, height);
  ui_panel->box(FL_FLAT_BOX);
  ui_panel->color(fl_rgb_color(33, 37, 43));

  Fl_Box *title_box = new Fl_Box(20, 12, 210, 30, "NEURO CARS");
  title_box->labelfont(FL_HELVETICA_BOLD);
  title_box->labelsize(22);
  title_box->labelcolor(fl_rgb_color(240, 245, 255));

  Fl_Choice *mode_choice = new Fl_Choice(20, 56, 210, 26, "Mode");
  mode_choice->align(FL_ALIGN_TOP_LEFT);
  mode_choice->labelcolor(fl_rgb_color(210, 220, 230));
  mode_choice->add("Training");
  mode_choice->add("Race vs AI");
  mode_choice->value(0);
  mode_choice->callback(SimulationWindow::mode_choice_cb, &win);

  Fl_Button *start_btn = new Fl_Button(20, 90, 210, 36, "START / RESTART");
  start_btn->color(fl_rgb_color(46, 160, 67));
  start_btn->labelcolor(FL_WHITE);
  start_btn->labelfont(FL_HELVETICA_BOLD);
  start_btn->labelsize(13);
  start_btn->callback(SimulationWindow::start_btn_cb, &win);

  Fl_Button *next_gen_btn = new Fl_Button(20, 132, 210, 32, "NEXT GEN / RESET");
  next_gen_btn->color(fl_rgb_color(47, 129, 247));
  next_gen_btn->labelcolor(FL_WHITE);
  next_gen_btn->labelfont(FL_HELVETICA_BOLD);
  next_gen_btn->labelsize(12);
  next_gen_btn->callback(SimulationWindow::next_gen_cb, &win);

  Fl_Button *save_btn = new Fl_Button(20, 170, 210, 32, "SAVE BEST BRAIN");
  save_btn->color(fl_rgb_color(210, 153, 34));
  save_btn->labelcolor(FL_WHITE);
  save_btn->labelfont(FL_HELVETICA_BOLD);
  save_btn->labelsize(12);
  save_btn->callback(SimulationWindow::save_btn_cb, &win);

  Fl_Button *load_btn = new Fl_Button(20, 208, 210, 32, "LOAD BEST BRAIN");
  load_btn->color(fl_rgb_color(130, 86, 219));
  load_btn->labelcolor(FL_WHITE);
  load_btn->labelfont(FL_HELVETICA_BOLD);
  load_btn->labelsize(12);
  load_btn->callback(SimulationWindow::load_btn_cb, &win);

  Fl_Button *clear_btn = new Fl_Button(20, 246, 210, 30, "CLEAR TRACK");
  clear_btn->color(fl_rgb_color(200, 60, 60));
  clear_btn->labelcolor(FL_WHITE);
  clear_btn->labelfont(FL_HELVETICA_BOLD);
  clear_btn->labelsize(12);
  clear_btn->callback(SimulationWindow::clear_btn_cb, &win);

  Fl_Value_Slider *cars_slider =
      new Fl_Value_Slider(20, 304, 210, 25, "Cars Population");
  cars_slider->type(FL_HOR_NICE_SLIDER);
  cars_slider->align(FL_ALIGN_TOP_LEFT);
  cars_slider->labelcolor(fl_rgb_color(210, 220, 230));
  cars_slider->textcolor(FL_WHITE);
  cars_slider->color(fl_rgb_color(44, 50, 60));
  cars_slider->selection_color(fl_rgb_color(60, 165, 250));
  cars_slider->bounds(5, 100);
  cars_slider->step(1);
  cars_slider->value(quantity_cars);
  cars_slider->callback(SimulationWindow::cars_slider_cb, &win);

  Fl_Value_Slider *speed_slider =
      new Fl_Value_Slider(20, 360, 210, 25, "Simulation Speed (x)");
  speed_slider->type(FL_HOR_NICE_SLIDER);
  speed_slider->align(FL_ALIGN_TOP_LEFT);
  speed_slider->labelcolor(fl_rgb_color(210, 220, 230));
  speed_slider->textcolor(FL_WHITE);
  speed_slider->color(fl_rgb_color(44, 50, 60));
  speed_slider->selection_color(fl_rgb_color(255, 200, 40));
  speed_slider->bounds(1, 10);
  speed_slider->step(1);
  speed_slider->value(1);
  speed_slider->callback(SimulationWindow::speed_slider_cb, &win);

  ui_panel->end();
  win.end();

  ui_panel->resizable(NULL);
  win.resizable(win);
  win.show();

  return Fl::run();
}