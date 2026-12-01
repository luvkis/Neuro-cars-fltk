#include "SimulationWindow.h"

SimulationWindow::SimulationWindow(int w, int h, const char *title)
    : Fl_Double_Window(w, h, title) {
  this->resizable(this);
  manager.init(population_size);
  Fl::add_timeout(1.0 / 60.0, timer_cb, this);
}

bool SimulationWindow::segmentsIntersect(Point A, Point B, Point C,
                                         Point D) const {
  double det = (A.x - B.x) * (C.y - D.y) - (A.y - B.y) * (C.x - D.x);
  if (std::abs(det) < 1e-9)
    return false;

  double t = ((A.x - C.x) * (C.y - D.y) - (A.y - C.y) * (C.x - D.x)) / det;
  double u = ((A.x - C.x) * (A.y - B.y) - (A.y - C.y) * (A.x - B.x)) / det;

  return (t > 0.001 && t < 0.999 && u > 0.001 && u < 0.999);
}

bool SimulationWindow::wallCrossesTrack(Point A, Point B,
                                        size_t skip_last) const {
  if (track.size() <= skip_last)
    return false;
  size_t limit = track.size() - skip_last;
  for (size_t i = 0; i < limit; ++i) {
    if (segmentsIntersect(A, B, track[i].start, track[i].end)) {
      return true;
    }
  }
  return false;
}

void SimulationWindow::eraseTrack(double mx, double my) {
  for (int i = static_cast<int>(track.size()) - 1; i >= 0; i--) {
    double d1 = std::hypot(mx - track[i].start.x, my - track[i].start.y);
    double d2 = std::hypot(mx - track[i].end.x, my - track[i].end.y);

    if (d1 <= eraser_radius || d2 <= eraser_radius) {
      track.erase(track.begin() + i);
      is_closed = false;
    }
  }
  checkpoints.clear();
  car_spawned = false;
  is_running = false;
}

bool SimulationWindow::addTrackSegment(double x1, double y1, double x2,
                                       double y2) {
  dx = x2 - x1;
  dy = y2 - y1;
  distance = std::hypot(dx, dy);
  if (distance <= 0)
    return false;

  nx = (-dy) / distance;
  ny = dx / distance;
  dir_x = dx / distance;
  dir_y = dy / distance;

  if (has_last_dir) {
    dot = last_dir_x * dir_x + last_dir_y * dir_y;
    double limit_dot = std::max(max_angular, 0.25);
    if (dot < limit_dot)
      return false;
  }

  new_left = {x2 + nx * track_width, y2 + ny * track_width};
  new_right = {x2 - nx * track_width, y2 - ny * track_width};

  Point seg_left_start =
      has_last_points ? last_left
                      : Point{x1 + nx * track_width, y1 + ny * track_width};
  Point seg_right_start =
      has_last_points ? last_right
                      : Point{x1 - nx * track_width, y1 - ny * track_width};

  if (segmentsIntersect(seg_left_start, new_left, seg_right_start, new_right)) {
    return false;
  }
  if (wallCrossesTrack(seg_left_start, new_left, 4) ||
      wallCrossesTrack(seg_right_start, new_right, 4)) {
    return false;
  }

  if (!has_last_points) {
    first_center = {x1, y1};
    first_left = seg_left_start;
    first_right = seg_right_start;
  }

  track.push_back({seg_left_start, new_left});
  track.push_back({seg_right_start, new_right});
  segment_count += 1;

  last_left = new_left;
  last_right = new_right;
  has_last_points = true;

  last_dir_x = dir_x;
  last_dir_y = dir_y;
  has_last_dir = true;

  return true;
}

void SimulationWindow::buildCheckpoints() {
  checkpoints.clear();
  for (size_t i = 0; i + 1 < track.size(); i += 2) {
    double mid_x = (track[i].start.x + track[i + 1].start.x) * 0.5;
    double mid_y = (track[i].start.y + track[i + 1].start.y) * 0.5;
    checkpoints.push_back({mid_x, mid_y});
  }
}

void SimulationWindow::checkCheckpointProgress(size_t idx) {
  if (checkpoints.empty() || idx >= cars.size() ||
      idx >= car_next_checkpoint.size())
    return;
  if (!cars[idx].is_alive)
    return;

  size_t target = car_next_checkpoint[idx] % checkpoints.size();
  double dist = std::hypot(cars[idx].position.x - checkpoints[target].x,
                           cars[idx].position.y - checkpoints[target].y);

  if (dist <= track_width * 1.4) {
    cars[idx].score += 25.0;
    car_next_checkpoint[idx] = (target + 1) % checkpoints.size();
  }
}

void SimulationWindow::syncCurrentBestToPopulation() {
  if (manager.population.empty())
    return;

  if (mode == SimMode::RaceVsAI) {
    for (size_t i = 1; i < cars.size() && (i - 1) < manager.population.size();
         ++i) {
      float cur_score = static_cast<float>(cars[i].score);
      if (cur_score > manager.population[i - 1].fitness) {
        manager.population[i - 1].fitness = cur_score;
      }
    }
  } else {
    for (size_t i = 0; i < cars.size() && i < manager.population.size(); ++i) {
      float cur_score = static_cast<float>(cars[i].score);
      if (cur_score > manager.population[i].fitness) {
        manager.population[i].fitness = cur_score;
      }
    }
  }

  auto best_it = std::max_element(
      manager.population.begin(), manager.population.end(),
      [](const Brain &a, const Brain &b) { return a.fitness < b.fitness; });

  if (best_it != manager.population.end() &&
      best_it != manager.population.begin()) {
    std::iter_swap(manager.population.begin(), best_it);
  }
}

void SimulationWindow::applyLoadedBrainToPopulation() {
  if (manager.population.empty())
    return;

  Brain loaded = manager.population[0];
  manager.population[0] = loaded;

  for (size_t i = 1; i < manager.population.size(); ++i) {
    Brain variant = loaded;
    variant.mutate(0.15f);
    variant.fitness = 0.0f;
    manager.population[i] = variant;
  }
  manager.population[0].fitness = 0.0f;
}

void SimulationWindow::respawnCars() {
  if (track.size() < 2)
    return;
  if (checkpoints.empty()) {
    buildCheckpoints();
  }

  double base_x = (track[0].start.x + track[1].start.x) / 2.0;
  double base_y = (track[0].start.y + track[1].start.y) / 2.0;
  double start_angle = std::atan2(track[0].end.y - track[0].start.y,
                                  track[0].end.x - track[0].start.x);

  cars.clear();
  car_next_checkpoint.clear();
  current_gen_best = 0.0;

  if (mode == SimMode::RaceVsAI) {
    int ai_count = std::max(1, population_size - 1);
    if (static_cast<int>(manager.population.size()) != ai_count) {
      manager.init(ai_count);
    }

    cars.emplace_back(base_x, base_y, start_angle, 2.5);
    car_next_checkpoint.push_back(1);

    for (int i = 0; i < ai_count; ++i) {
      double offset_x = (rand() % spawn_rand) - var;
      double offset_y = (rand() % spawn_rand) - var;
      cars.emplace_back(base_x + offset_x, base_y + offset_y, start_angle, 2.5);
      car_next_checkpoint.push_back(1);
    }

    manager.alive_cars_count = ai_count;
  } else {
    if (static_cast<int>(manager.population.size()) != population_size) {
      manager.init(population_size);
    }

    for (int i = 0; i < population_size; ++i) {
      double offset_x = (rand() % spawn_rand) - var;
      double offset_y = (rand() % spawn_rand) - var;
      cars.emplace_back(base_x + offset_x, base_y + offset_y, start_angle, 2.5);
      car_next_checkpoint.push_back(1);
    }

    manager.alive_cars_count = population_size;
  }

  car_spawned = true;
}

int SimulationWindow::handle(int event) {
  if (event == FL_KEYDOWN || event == FL_KEYUP) {
    bool down = (event == FL_KEYDOWN);
    int key = Fl::event_key();
    if (key == FL_Left || key == 'a' || key == 'A') {
      key_left = down;
      return 1;
    }
    if (key == FL_Right || key == 'd' || key == 'D') {
      key_right = down;
      return 1;
    }
    if (key == FL_Up || key == 'w' || key == 'W') {
      key_up = down;
      return 1;
    }
    if (key == FL_Down || key == 's' || key == 'S') {
      key_down = down;
      return 1;
    }
  }

  int mouse_x = Fl::event_x();
  int mouse_y = Fl::event_y();

  if (!is_drawing && !is_erasing && mouse_x <= len_work_zone) {
    return Fl_Double_Window::handle(event);
  }

  bool is_out_of_board =
      (mouse_x <= max_draw_left) || (mouse_y <= max_draw_other) ||
      (mouse_y >= h() - max_draw_other) || (mouse_x >= w() - max_draw_other);

  if (event == FL_PUSH && Fl::event_button() == FL_LEFT_MOUSE) {
    if (is_out_of_board)
      return 1;
    is_drawing = true;
    track.clear();
    checkpoints.clear();
    cars.clear();
    is_closed = false;
    is_running = false;
    car_spawned = false;
    has_last_points = false;
    has_last_dir = false;
    segment_count = 0;
    start_x = mouse_x;
    start_y = mouse_y;
    end_x = start_x;
    end_y = start_y;
    redraw();
    return 1;
  } else if (event == FL_PUSH && Fl::event_button() == FL_RIGHT_MOUSE) {
    is_erasing = true;
    eraseTrack(mouse_x, mouse_y);
    redraw();
    return 1;
  } else if (event == FL_DRAG && is_drawing) {
    if (is_out_of_board)
      return 1;
    end_x = mouse_x;
    end_y = mouse_y;
    distance = std::hypot(end_x - start_x, end_y - start_y);
    dist_to_start = std::hypot(end_x - first_center.x, end_y - first_center.y);

    if (segment_count >= 4 && dist_to_start <= min_dist_start) {
      if (!wallCrossesTrack(last_left, first_left, 2) &&
          !wallCrossesTrack(last_right, first_right, 2)) {
        track.push_back({last_left, first_left});
        track.push_back({last_right, first_right});
        is_closed = true;
        is_drawing = false;
        has_last_points = false;
        has_last_dir = false;
        segment_count = 0;
        buildCheckpoints();
      }
      redraw();
      return 1;
    } else if (distance >= min_distance && distance <= max_distance) {
      if (addTrackSegment(start_x, start_y, end_x, end_y)) {
        start_x = end_x;
        start_y = end_y;
      }
    }
    redraw();
    return 1;
  } else if (event == FL_DRAG && is_erasing) {
    eraseTrack(mouse_x, mouse_y);
    redraw();
    return 1;
  } else if (event == FL_RELEASE && is_drawing) {
    is_drawing = false;
    track.clear();
    checkpoints.clear();
    is_closed = false;
    has_last_points = false;
    has_last_dir = false;
    car_spawned = false;
    segment_count = 0;
    redraw();
    return 1;
  } else if (event == FL_RELEASE && is_erasing) {
    is_erasing = false;
    redraw();
    return 1;
  }

  return Fl_Double_Window::handle(event);
}

void SimulationWindow::start_btn_cb(Fl_Widget *, void *data) {
  auto *win = static_cast<SimulationWindow *>(data);
  if (!win)
    return;

  if (win->is_closed && win->track.size() >= 2) {
    win->manager.current_generation = 0;
    win->best_score = 0.0;
    win->score_history.clear();

    int ai_count = (win->mode == SimMode::RaceVsAI)
                       ? std::max(1, win->population_size - 1)
                       : win->population_size;

    // Всегда стартуем с нуля; сохранённый мозг грузится отдельно по кнопке Load
    win->manager.init(ai_count);
    win->respawnCars();
    win->is_running = true;
    win->redraw();
  } else {
    std::cout << "Draw a closed track first!" << std::endl;
  }
}

void SimulationWindow::next_gen_cb(Fl_Widget *, void *data) {
  auto *win = static_cast<SimulationWindow *>(data);
  if (!win || !win->is_running || !win->car_spawned)
    return;

  if (win->mode == SimMode::RaceVsAI) {
    for (size_t i = 1; i < win->cars.size(); ++i) {
      win->manager.getBrain(static_cast<int>(i - 1)).fitness =
          static_cast<float>(win->cars[i].score);
    }
  } else {
    for (size_t i = 0; i < win->cars.size(); ++i) {
      win->manager.getBrain(static_cast<int>(i)).fitness =
          static_cast<float>(win->cars[i].score);
    }
  }

  win->score_history.push_back(win->current_gen_best);
  win->manager.breedNextGeneration();
  win->respawnCars();
  win->redraw();
}

void SimulationWindow::save_btn_cb(Fl_Widget *, void *data) {
  auto *win = static_cast<SimulationWindow *>(data);
  if (!win || win->manager.population.empty())
    return;

  win->syncCurrentBestToPopulation();
  win->manager.saveBestBrain("best_brain.txt");
  std::cout << "Best brain from current population saved (fitness: "
            << win->manager.population[0].fitness << ")!" << std::endl;
}

void SimulationWindow::load_btn_cb(Fl_Widget *, void *data) {
  auto *win = static_cast<SimulationWindow *>(data);
  if (!win)
    return;

  int ai_count = (win->mode == SimMode::RaceVsAI)
                     ? std::max(1, win->population_size - 1)
                     : win->population_size;

  if (static_cast<int>(win->manager.population.size()) != ai_count) {
    win->manager.init(ai_count);
  }

  win->manager.loadBestBrain("best_brain.txt");
  win->applyLoadedBrainToPopulation();

  if (win->is_closed && win->track.size() >= 2) {
    win->respawnCars();
    win->is_running = true;
  }
  win->redraw();
  std::cout << "Loaded best_brain.txt into population!" << std::endl;
}

void SimulationWindow::clear_btn_cb(Fl_Widget *, void *data) {
  auto *win = static_cast<SimulationWindow *>(data);
  if (!win)
    return;

  win->track.clear();
  win->checkpoints.clear();
  win->cars.clear();
  win->is_closed = false;
  win->is_running = false;
  win->car_spawned = false;
  win->has_last_points = false;
  win->has_last_dir = false;
  win->segment_count = 0;
  win->redraw();
}

void SimulationWindow::cars_slider_cb(Fl_Widget *w, void *data) {
  auto *slider = static_cast<Fl_Value_Slider *>(w);
  auto *win = static_cast<SimulationWindow *>(data);
  if (win && slider) {
    win->population_size = static_cast<int>(slider->value());
  }
}

void SimulationWindow::speed_slider_cb(Fl_Widget *w, void *data) {
  auto *slider = static_cast<Fl_Value_Slider *>(w);
  auto *win = static_cast<SimulationWindow *>(data);
  if (win && slider) {
    win->sim_speed = static_cast<int>(slider->value());
  }
}

void SimulationWindow::mode_choice_cb(Fl_Widget *w, void *data) {
  auto *choice = static_cast<Fl_Choice *>(w);
  auto *win = static_cast<SimulationWindow *>(data);
  if (win && choice) {
    win->mode = (choice->value() == 1) ? SimMode::RaceVsAI : SimMode::Training;
    if (win->is_closed && win->track.size() >= 2) {
      int ai_count = (win->mode == SimMode::RaceVsAI)
                         ? std::max(1, win->population_size - 1)
                         : win->population_size;
      win->manager.init(ai_count);
      win->respawnCars();
      win->is_running = true;
      win->redraw();
    }
  }
}

void SimulationWindow::timer_cb(void *data) {
  auto *win = static_cast<SimulationWindow *>(data);
  if (win) {
    int steps = (win->mode == SimMode::RaceVsAI) ? 1 : win->sim_speed;
    for (int step = 0; step < steps; ++step) {
      win->updateSimulation();
    }
    win->redraw();
    Fl::repeat_timeout(1.0 / 60.0, timer_cb, data);
  }
}

void SimulationWindow::updateSimulation() {
  if (!is_running || !car_spawned || !is_closed || track.size() < 2)
    return;

  if (mode == SimMode::RaceVsAI) {
    if (cars.empty())
      return;

    if (cars[0].is_alive) {
      double steer_player = 0.0;
      if (key_left)
        steer_player -= 1.0;
      if (key_right)
        steer_player += 1.0;

      double throttle_player = 0.25;
      if (key_up)
        throttle_player = 1.0;
      else if (key_down)
        throttle_player = -1.0;

      cars[0].applySteering(steer_player);
      cars[0].setThrottle(throttle_player);
      cars[0].getSensorReadings(track);
      cars[0].update(track);
      checkCheckpointProgress(0);
    }

    int ai_alive = 0;
    for (size_t i = 1; i < cars.size(); ++i) {
      if (!cars[i].is_alive)
        continue;

      auto readings = cars[i].getSensorReadings(track);
      float s0 = static_cast<float>(readings[0] / cars[i].sensor_length);
      float s1 = static_cast<float>(readings[1] / cars[i].sensor_length);
      float s2 = static_cast<float>(readings[2] / cars[i].sensor_length);
      float s3 = static_cast<float>(readings[3] / cars[i].sensor_length);
      float s4 = static_cast<float>(readings[4] / cars[i].sensor_length);

      int brain_idx = static_cast<int>(i - 1);
      Brain &brain = manager.getBrain(brain_idx);
      float steer_ai = brain.think(s0, s1, s2, s3, s4);
      float throttle_ai = brain.thinkSpeed(s0, s1, s2, s3, s4);

      cars[i].applySteering(steer_ai);
      cars[i].setThrottle(throttle_ai);
      cars[i].update(track);
      checkCheckpointProgress(i);

      if (cars[i].score > current_gen_best) {
        current_gen_best = cars[i].score;
      }
      if (cars[i].score > best_score) {
        best_score = cars[i].score;
      }

      if (!cars[i].is_alive) {
        brain.fitness = static_cast<float>(cars[i].score);
      } else {
        ++ai_alive;
      }
    }

    int total_alive = ai_alive + (cars[0].is_alive ? 1 : 0);
    manager.alive_cars_count = ai_alive;

    if (total_alive == 0) {
      score_history.push_back(current_gen_best);
      manager.breedNextGeneration();
      respawnCars();
    }
    return;
  }

  int prev_gen = manager.current_generation;

  for (size_t i = 0; i < cars.size(); ++i) {
    if (!cars[i].is_alive)
      continue;

    auto readings = cars[i].getSensorReadings(track);
    float s0 = static_cast<float>(readings[0] / cars[i].sensor_length);
    float s1 = static_cast<float>(readings[1] / cars[i].sensor_length);
    float s2 = static_cast<float>(readings[2] / cars[i].sensor_length);
    float s3 = static_cast<float>(readings[3] / cars[i].sensor_length);
    float s4 = static_cast<float>(readings[4] / cars[i].sensor_length);

    Brain &brain = manager.getBrain(static_cast<int>(i));
    float steer = brain.think(s0, s1, s2, s3, s4);
    float throttle = brain.thinkSpeed(s0, s1, s2, s3, s4);

    cars[i].applySteering(steer);
    cars[i].setThrottle(throttle);
    cars[i].update(track);
    checkCheckpointProgress(i);

    if (cars[i].score > current_gen_best) {
      current_gen_best = cars[i].score;
    }
    if (cars[i].score > best_score) {
      best_score = cars[i].score;
    }

    if (!cars[i].is_alive) {
      brain.fitness = static_cast<float>(cars[i].score);
      manager.carCrashed();
    }
  }

  if (manager.current_generation > prev_gen) {
    score_history.push_back(current_gen_best);
    respawnCars();
  }
}

void SimulationWindow::drawCar(Car &car, bool is_leader, bool is_player) {
  double cx = car.position.x;
  double cy = car.position.y;
  double ca = std::cos(car.angle);
  double sa = std::sin(car.angle);

  auto rot = [&](double lx, double ly) -> Point {
    return {cx + lx * ca - ly * sa, cy + lx * sa + ly * ca};
  };

  if ((is_leader || is_player) && car.is_alive) {
    auto endpoints = car.getSensorEndPoints();
    for (const auto &ep : endpoints) {
      Point hit_pt = ep;
      double min_d = car.sensor_length;
      bool hit_any = false;

      for (const auto &wall : track) {
        RayHit hit =
            car.getIntersection(car.position, ep, wall.start, wall.end);
        if (hit.has_hit && hit.distance < min_d) {
          min_d = hit.distance;
          hit_pt = hit.hit_point;
          hit_any = true;
        }
      }

      fl_color(fl_rgb_color(255, 235, 120));
      fl_line_style(FL_SOLID, 1);
      fl_line(static_cast<int>(cx), static_cast<int>(cy),
              static_cast<int>(hit_pt.x), static_cast<int>(hit_pt.y));

      if (hit_any) {
        fl_color(fl_rgb_color(255, 80, 80));
        fl_pie(static_cast<int>(hit_pt.x - 3), static_cast<int>(hit_pt.y - 3),
               6, 6, 0, 360);
      }
    }
  }

  Point p1 = rot(-9, -5);
  Point p2 = rot(5, -5);
  Point p3 = rot(10, -3);
  Point p4 = rot(10, 3);
  Point p5 = rot(5, 5);
  Point p6 = rot(-9, 5);

  if (!car.is_alive) {
    fl_color(fl_rgb_color(95, 100, 110));
  } else if (is_player) {
    fl_color(fl_rgb_color(46, 204, 113));
  } else if (is_leader) {
    fl_color(fl_rgb_color(255, 200, 40));
  } else {
    fl_color(fl_rgb_color(60, 165, 250));
  }

  fl_begin_polygon();
  fl_vertex(p1.x, p1.y);
  fl_vertex(p2.x, p2.y);
  fl_vertex(p3.x, p3.y);
  fl_vertex(p4.x, p4.y);
  fl_vertex(p5.x, p5.y);
  fl_vertex(p6.x, p6.y);
  fl_end_polygon();

  fl_color(FL_BLACK);
  fl_line_style(FL_SOLID, 1);
  fl_begin_loop();
  fl_vertex(p1.x, p1.y);
  fl_vertex(p2.x, p2.y);
  fl_vertex(p3.x, p3.y);
  fl_vertex(p4.x, p4.y);
  fl_vertex(p5.x, p5.y);
  fl_vertex(p6.x, p6.y);
  fl_end_loop();

  Point w1 = rot(-2, -3.5);
  Point w2 = rot(4, -3.2);
  Point w3 = rot(4, 3.2);
  Point w4 = rot(-2, 3.5);
  fl_color(fl_rgb_color(30, 35, 45));
  fl_begin_polygon();
  fl_vertex(w1.x, w1.y);
  fl_vertex(w2.x, w2.y);
  fl_vertex(w3.x, w3.y);
  fl_vertex(w4.x, w4.y);
  fl_end_polygon();
}

void SimulationWindow::drawScoreGraph(int gx, int gy, int gw, int gh) {
  fl_rectf(gx, gy, gw, gh, fl_rgb_color(28, 32, 38));
  fl_color(fl_rgb_color(75, 85, 100));
  fl_line_style(FL_SOLID, 1);
  fl_rect(gx, gy, gw, gh);

  if (score_history.size() < 2) {
    fl_color(fl_rgb_color(140, 150, 165));
    fl_font(FL_HELVETICA, 11);
    fl_draw("Graph: waiting for gens...", gx + 10, gy + gh / 2 + 4);
    return;
  }

  double max_val = 1.0;
  for (double v : score_history) {
    if (v > max_val)
      max_val = v;
  }

  fl_color(fl_rgb_color(80, 220, 120));
  fl_line_style(FL_SOLID, 2);
  size_t n = score_history.size();
  for (size_t i = 0; i + 1 < n; ++i) {
    int x1 = gx + 8 +
             static_cast<int>((gw - 16) * (static_cast<double>(i) / (n - 1)));
    int y1 = gy + gh - 8 -
             static_cast<int>((gh - 16) * (score_history[i] / max_val));
    int x2 =
        gx + 8 +
        static_cast<int>((gw - 16) * (static_cast<double>(i + 1) / (n - 1)));
    int y2 = gy + gh - 8 -
             static_cast<int>((gh - 16) * (score_history[i + 1] / max_val));
    fl_line(x1, y1, x2, y2);
  }
}

void SimulationWindow::draw() {
  Fl_Double_Window::draw();

  // 🌿 Приглушённый травяной фон
  fl_rectf(len_work_zone, 0, w() - len_work_zone, h(),
           fl_rgb_color(44, 92, 62));

  // 🧱 Граница рабочей зоны
  fl_color(fl_rgb_color(20, 23, 28));
  fl_line_style(FL_SOLID, 3);
  fl_line(len_work_zone, 0, len_work_zone, h());

  // 🛣️ Полотно трассы и разметка
  if (is_closed) {
    fl_color(fl_rgb_color(52, 57, 65));
    for (size_t i = 0; i + 1 < track.size(); i += 2) {
      fl_begin_polygon();
      fl_vertex(track[i].start.x, track[i].start.y);
      fl_vertex(track[i].end.x, track[i].end.y);
      fl_vertex(track[i + 1].end.x, track[i + 1].end.y);
      fl_vertex(track[i + 1].start.x, track[i + 1].start.y);
      fl_end_polygon();
    }

    // Осевая пунктирная линия по центру дороги
    fl_color(fl_rgb_color(140, 148, 160));
    fl_line_style(FL_DASH, 2);
    for (size_t i = 0; i + 1 < track.size(); i += 2) {
      int mx1 =
          static_cast<int>((track[i].start.x + track[i + 1].start.x) * 0.5);
      int my1 =
          static_cast<int>((track[i].start.y + track[i + 1].start.y) * 0.5);
      int mx2 = static_cast<int>((track[i].end.x + track[i + 1].end.x) * 0.5);
      int my2 = static_cast<int>((track[i].end.y + track[i + 1].end.y) * 0.5);
      fl_line(mx1, my1, mx2, my2);
    }

    // Стартовая линия
    fl_color(fl_rgb_color(245, 247, 250));
    fl_line_style(FL_SOLID, 4);
    fl_line(
        static_cast<int>(track[0].start.x), static_cast<int>(track[0].start.y),
        static_cast<int>(track[1].start.x), static_cast<int>(track[1].start.y));
  }

  // 🚧 Красно-белые поребрики по стенам трассы
  fl_line_style(FL_SOLID, 3);
  for (size_t i = 0; i < track.size(); ++i) {
    fl_color((i / 2) % 2 == 0 ? fl_rgb_color(235, 238, 242)
                              : fl_rgb_color(214, 69, 65));
    fl_line(static_cast<int>(track[i].start.x),
            static_cast<int>(track[i].start.y),
            static_cast<int>(track[i].end.x), static_cast<int>(track[i].end.y));
  }

  // 🏎️ Машинки
  if (car_spawned && is_closed) {
    if (mode == SimMode::RaceVsAI && !cars.empty()) {
      for (size_t i = 1; i < cars.size(); ++i) {
        drawCar(cars[i], i == 1, false);
      }
      drawCar(cars[0], false, true);
    } else {
      int leader_idx = -1;
      double max_alive_score = -1.0;
      for (size_t i = 0; i < cars.size(); ++i) {
        if (cars[i].is_alive && cars[i].score > max_alive_score) {
          max_alive_score = cars[i].score;
          leader_idx = static_cast<int>(i);
        }
      }

      for (size_t i = 0; i < cars.size(); ++i) {
        if (static_cast<int>(i) != leader_idx) {
          drawCar(cars[i], false, false);
        }
      }
      if (leader_idx >= 0) {
        drawCar(cars[leader_idx], true, false);
      }
    }
  }

  // ✏️ Линия рисования и подсветка точки замыкания
  if (is_drawing) {
    fl_color(fl_rgb_color(255, 196, 54));
    fl_line_style(FL_DOT, 2);
    fl_line(static_cast<int>(start_x), static_cast<int>(start_y),
            static_cast<int>(end_x), static_cast<int>(end_y));

    if (segment_count >= 4) {
      double d_start =
          std::hypot(end_x - first_center.x, end_y - first_center.y);
      fl_color(d_start <= min_dist_start ? fl_rgb_color(80, 220, 120)
                                         : fl_rgb_color(220, 225, 235));
      fl_line_style(FL_SOLID, 2);
      fl_circle(first_center.x, first_center.y, min_dist_start);
    }
  }

  // 📊 Карточка статистики
  fl_rectf(20, 485, 210, 110, fl_rgb_color(44, 50, 60));
  fl_color(fl_rgb_color(75, 85, 100));
  fl_line_style(FL_SOLID, 1);
  fl_rect(20, 485, 210, 110);

  fl_color(fl_rgb_color(235, 240, 245));
  fl_font(FL_HELVETICA_BOLD, 14);
  if (mode == SimMode::RaceVsAI) {
    std::string gen_str =
        "Gen: " + std::to_string(manager.current_generation) +
        " | AI Alive: " + std::to_string(manager.alive_cars_count);
    std::string p_score =
        "You (Green): " +
        std::to_string(!cars.empty() ? static_cast<int>(cars[0].score) : 0);
    std::string best_str =
        "Best Score: " + std::to_string(static_cast<int>(best_score));
    fl_draw("MODE: RACE + EVOLVE", 30, 510);
    fl_draw(gen_str.c_str(), 30, 536);
    fl_draw(p_score.c_str(), 30, 560);
    fl_draw(best_str.c_str(), 30, 584);
  } else {
    std::string gen_text =
        "Generation: " + std::to_string(manager.current_generation);
    std::string alive_text =
        "Alive: " + std::to_string(manager.alive_cars_count) + " / " +
        std::to_string(cars.size());
    std::string score_text =
        "Best Score: " + std::to_string(static_cast<int>(best_score));

    fl_draw(gen_text.c_str(), 30, 514);
    fl_draw(alive_text.c_str(), 30, 542);
    fl_draw(score_text.c_str(), 30, 570);
  }

  // 📈 График прогресса по поколениям
  drawScoreGraph(20, 602, 210, 72);

  // ⌨️ Подсказки управления
  fl_color(fl_rgb_color(150, 160, 175));
  fl_font(FL_HELVETICA, 11);
  fl_draw("LMB: Draw track | RMB: Erase", 25, 692);
  fl_draw("Arrows / WASD: Steer & Gas", 25, 708);

  fl_line_style(0);
}