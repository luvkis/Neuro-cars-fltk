#include "SimulationWindow.h"

int main() {
  Fl::scheme("gtk+");

  SimulationWindow win(length, height, "AI Racing Simulation");

  Fl_Group *ui_panel = new Fl_Group(0, 0, len_work_zone, height);
  ui_panel->box(FL_FLAT_BOX);
  ui_panel->color(fl_rgb_color(33, 37, 43));

  // Заголовок панели
  Fl_Box *title_box = new Fl_Box(20, 20, 210, 40, "NEURO CARS");
  title_box->labelfont(FL_HELVETICA_BOLD);
  title_box->labelsize(22);
  title_box->labelcolor(fl_rgb_color(240, 245, 255));

  // Кнопка START / RESTART
  Fl_Button *start_btn = new Fl_Button(20, 75, 210, 48, "START / RESTART");
  start_btn->color(fl_rgb_color(46, 160, 67));
  start_btn->labelcolor(FL_WHITE);
  start_btn->labelfont(FL_HELVETICA_BOLD);
  start_btn->labelsize(14);
  start_btn->callback(SimulationWindow::start_btn_cb, &win);

  // Кнопка NEXT GEN
  Fl_Button *next_gen_btn = new Fl_Button(20, 135, 210, 40, "NEXT GENERATION");
  next_gen_btn->color(fl_rgb_color(47, 129, 247));
  next_gen_btn->labelcolor(FL_WHITE);
  next_gen_btn->labelfont(FL_HELVETICA_BOLD);
  next_gen_btn->labelsize(13);
  next_gen_btn->callback(SimulationWindow::next_gen_cb, &win);

  // Кнопка SAVE BEST
  Fl_Button *save_btn = new Fl_Button(20, 185, 210, 40, "SAVE BEST BRAIN");
  save_btn->color(fl_rgb_color(210, 153, 34));
  save_btn->labelcolor(FL_WHITE);
  save_btn->labelfont(FL_HELVETICA_BOLD);
  save_btn->labelsize(13);
  save_btn->callback(SimulationWindow::save_btn_cb, &win);

  // Кнопка CLEAR TRACK
  Fl_Button *clear_btn = new Fl_Button(20, 235, 210, 36, "CLEAR TRACK");
  clear_btn->color(fl_rgb_color(200, 60, 60));
  clear_btn->labelcolor(FL_WHITE);
  clear_btn->labelfont(FL_HELVETICA_BOLD);
  clear_btn->labelsize(13);
  clear_btn->callback(SimulationWindow::clear_btn_cb, &win);

  // Слайдер количества машинок (минимум 5, чтобы не ломать breedNextGeneration)
  Fl_Value_Slider *cars_slider =
      new Fl_Value_Slider(20, 315, 210, 30, "Cars Population");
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

  // Слайдер скорости симуляции
  Fl_Value_Slider *speed_slider =
      new Fl_Value_Slider(20, 390, 210, 30, "Simulation Speed (x)");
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