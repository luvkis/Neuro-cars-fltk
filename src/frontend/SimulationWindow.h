#pragma once

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Value_Slider.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "ai_brain.h"
#include "car.h"
#include "constants.h"

enum class SimMode { Training = 0, RaceVsAI = 1 };

class SimulationWindow : public Fl_Double_Window {
public:
  bool has_last_points = false, has_last_dir = false;
  bool is_drawing = false, is_running = false, is_erasing = false,
       is_closed = false;
  bool car_spawned = false;

  double start_x = 0, start_y = 0, end_x = 0, end_y = 0;
  double dir_x = 0, dir_y = 0, last_dir_x = 0, last_dir_y = 0;

  double distance = 0, dot = 0, dist_to_start = 0;
  double dx = 0, dy = 0, nx = 0, ny = 0;

  Point last_left{}, last_right{}, new_left{}, new_right{};
  Point first_left{}, first_right{}, first_center{};

  int segment_count = 0;

  SimMode mode = SimMode::Training;
  int population_size = quantity_cars;
  int sim_speed = 1;
  double best_score = 0.0;
  double current_gen_best = 0.0;
  std::vector<double> score_history;

  std::vector<Point> checkpoints;
  std::vector<size_t> car_next_checkpoint;

  bool key_left = false;
  bool key_right = false;
  bool key_up = false;
  bool key_down = false;

  EvolutionManager manager;
  std::vector<Car> cars;
  std::vector<Wall> track;

  SimulationWindow(int w, int h, const char *title);

  void eraseTrack(double mx, double my);
  bool segmentsIntersect(Point A, Point B, Point C, Point D) const;
  bool wallCrossesTrack(Point A, Point B, size_t skip_last) const;
  bool addTrackSegment(double x1, double y1, double x2, double y2);
  void buildCheckpoints();
  void checkCheckpointProgress(size_t idx);
  void syncCurrentBestToPopulation();
  void applyLoadedBrainToPopulation();
  void respawnCars();
  void updateSimulation();
  void drawCar(Car &car, bool is_leader, bool is_player);
  void drawScoreGraph(int gx, int gy, int gw, int gh);

  int handle(int event) override;
  void draw() override;

  static void start_btn_cb(Fl_Widget *w, void *data);
  static void next_gen_cb(Fl_Widget *w, void *data);
  static void save_btn_cb(Fl_Widget *w, void *data);
  static void load_btn_cb(Fl_Widget *w, void *data);
  static void clear_btn_cb(Fl_Widget *w, void *data);
  static void cars_slider_cb(Fl_Widget *w, void *data);
  static void speed_slider_cb(Fl_Widget *w, void *data);
  static void mode_choice_cb(Fl_Widget *w, void *data);
  static void timer_cb(void *data);
};