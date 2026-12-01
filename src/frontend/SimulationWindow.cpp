#include "SimulationWindow.h"

SimulationWindow::SimulationWindow(int w, int h, const char *title)
    : Fl_Double_Window(w, h, title) {
  this->resizable(this);
  manager.init(population_size);
  manager.loadBestBrain("best_brain.txt");
  Fl::add_timeout(1.0 / 60.0, timer_cb, this);
}

bool SimulationWindow::segmentsIntersect(Point A, Point B, Point C,
                                         Point D) const {
  double det = (A.x - B.x) * (C.y - D.y) - (A.y - B.y) * (C.x - D.x);
  if (std::abs(det) < 1e-9)
    return false;

  double t = ((A.x - C.x) * (C.y - D.y) - (A.y - C.y) * (C.x - D.x)) / det;
  double u = ((A.x - C.x) * (A.y - B.y) - (A.y - C.y) * (A.x - B.x)) / det;

  // Строго внутри отрезков, чтобы касание соседних стен не считалось
  // пересечением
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
  dir_x = ny;
  dir_y = -nx;

  if (has_last_dir) {
    dot = last_dir_x * dir_x + last_dir_y * dir_y;
    if (dot < max_angular)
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

  // Запрещаем самопересечение новых стен между собой и со старой трассой
  if (segmentsIntersect(seg_left_start, new_left, seg_right_start, new_right)) {
    return false;
  }
  if (wallCrossesTrack(seg_left_start, new_left, 2) ||
      wallCrossesTrack(seg_right_start, new_right, 2)) {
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

void SimulationWindow::respawnCars() {
  if (track.size() < 2)
    return;

  double base_x = (track[0].start.x + track[1].start.x) / 2.0;
  double base_y = (track[0].start.y + track[1].start.y) / 2.0;
  double start_angle = std::atan2(track[0].end.y - track[0].start.y,
                                  track[0].end.x - track[0].start.x);

  cars.clear();
  size_t count = manager.population.size();
  for (size_t i = 0; i < count; ++i) {
    double offset_x = (rand() % spawn_rand) - var;
    double offset_y = (rand() % spawn_rand) - var;
    cars.emplace_back(base_x + offset_x, base_y + offset_y, start_angle, 2.5);
  }
  car_spawned = true;
}

int SimulationWindow::handle(int event) {
  int mouse_x = Fl::event_x();
  int mouse_y = Fl::event_y();

  // Все события на левой панели отдаём виджетам FLTK (кнопкам и слайдерам)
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
    win->manager.init(win->population_size);
    win->manager.loadBestBrain("best_brain.txt");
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

  for (size_t i = 0; i < win->cars.size(); ++i) {
    win->manager.getBrain(static_cast<int>(i)).fitness =
        static_cast<float>(win->cars[i].score);
  }
  win->manager.breedNextGeneration();
  win->respawnCars();
  win->redraw();
}

void SimulationWindow::save_btn_cb(Fl_Widget *, void *data) {
  auto *win = static_cast<SimulationWindow *>(data);
  if (!win || win->manager.population.empty())
    return;

  win->manager.saveBestBrain("best_brain.txt");
  std::cout << "Best brain saved to best_brain.txt!" << std::endl;
}

void SimulationWindow::clear_btn_cb(Fl_Widget *, void *data) {
  auto *win = static_cast<SimulationWindow *>(data);
  if (!win)
    return;

  win->track.clear();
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

void SimulationWindow::timer_cb(void *data) {
  auto *win = static_cast<SimulationWindow *>(data);
  if (win) {
    for (int step = 0; step < win->sim_speed; ++step) {
      win->updateSimulation();
    }
    win->redraw();
    Fl::repeat_timeout(1.0 / 60.0, timer_cb, data);
  }
}

void SimulationWindow::updateSimulation() {
  if (!is_running || !car_spawned || !is_closed || track.size() < 2)
    return;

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

    float steer =
        manager.getBrain(static_cast<int>(i)).think(s0, s1, s2, s3, s4);
    cars[i].applySteering(steer);
    cars[i].update(track);

    if (cars[i].score > best_score) {
      best_score = cars[i].score;
    }

    if (!cars[i].is_alive) {
      manager.getBrain(static_cast<int>(i)).fitness =
          static_cast<float>(cars[i].score);
      manager.carCrashed();
    }
  }

  if (manager.current_generation > prev_gen) {
    respawnCars();
  }
}

void SimulationWindow::drawCar(Car &car, bool is_leader) {
  double cx = car.position.x;
  double cy = car.position.y;
  double ca = std::cos(car.angle);
  double sa = std::sin(car.angle);

  auto rot = [&](double lx, double ly) -> Point {
    return {cx + lx * ca - ly * sa, cy + lx * sa + ly * ca};
  };

  // Лучи сенсоров рисуем только для лидера
  if (is_leader && car.is_alive) {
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

  // Корпус машинки (спорткар с суженным носом)
  Point p1 = rot(-9, -5);
  Point p2 = rot(5, -5);
  Point p3 = rot(10, -3);
  Point p4 = rot(10, 3);
  Point p5 = rot(5, 5);
  Point p6 = rot(-9, 5);

  if (!car.is_alive) {
    fl_color(fl_rgb_color(95, 100, 110));
  } else if (is_leader) {
    fl_color(fl_rgb_color(255, 200, 40)); // Золотой лидер
  } else {
    fl_color(fl_rgb_color(60, 165, 250)); // Голубые машины
  }

  fl_begin_polygon();
  fl_vertex(p1.x, p1.y);
  fl_vertex(p2.x, p2.y);
  fl_vertex(p3.x, p3.y);
  fl_vertex(p4.x, p4.y);
  fl_vertex(p5.x, p5.y);
  fl_vertex(p6.x, p6.y);
  fl_end_polygon();

  // Контур корпуса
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

  // Лобовое стекло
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

void SimulationWindow::draw() {
  Fl_Double_Window::draw();

  // Травяной фон справа от панели
  fl_rectf(len_work_zone, 0, w() - len_work_zone, h(),
           fl_rgb_color(56, 118, 64));

  // Разделитель панели и сцены
  fl_color(fl_rgb_color(20, 23, 28));
  fl_line_style(FL_SOLID, 3);
  fl_line(len_work_zone, 0, len_work_zone, h());

  // Асфальт трассы
  if (is_closed) {
    fl_color(fl_rgb_color(68, 74, 82));
    for (size_t i = 0; i + 1 < track.size(); i += 2) {
      fl_begin_polygon();
      fl_vertex(track[i].start.x, track[i].start.y);
      fl_vertex(track[i].end.x, track[i].end.y);
      fl_vertex(track[i + 1].end.x, track[i + 1].end.y);
      fl_vertex(track[i + 1].start.x, track[i + 1].start.y);
      fl_end_polygon();
    }
    // Стартовая линия
    fl_color(FL_WHITE);
    fl_line_style(FL_SOLID, 4);
    fl_line(
        static_cast<int>(track[0].start.x), static_cast<int>(track[0].start.y),
        static_cast<int>(track[1].start.x), static_cast<int>(track[1].start.y));
  }

  // Бортики трассы
  fl_color(fl_rgb_color(235, 235, 235));
  fl_line_style(FL_SOLID, 3);
  for (const auto &wall : track) {
    fl_line(static_cast<int>(wall.start.x), static_cast<int>(wall.start.y),
            static_cast<int>(wall.end.x), static_cast<int>(wall.end.y));
  }

  // Отрисовка машин (лидера рисуем последним, чтобы он был поверх всех)
  if (car_spawned && is_closed) {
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
        drawCar(cars[i], false);
      }
    }
    if (leader_idx >= 0) {
      drawCar(cars[leader_idx], true);
    }
  }

  if (is_drawing) {
    fl_color(fl_rgb_color(255, 90, 90));
    fl_line_style(FL_DOT, 2);
    fl_line(static_cast<int>(start_x), static_cast<int>(start_y),
            static_cast<int>(end_x), static_cast<int>(end_y));
  }

  // Карточка статистики на левой панели
  fl_rectf(20, 500, 210, 120, fl_rgb_color(44, 50, 60));
  fl_color(fl_rgb_color(75, 85, 100));
  fl_line_style(FL_SOLID, 1);
  fl_rect(20, 500, 210, 120);

  fl_color(fl_rgb_color(235, 240, 245));
  fl_font(FL_HELVETICA_BOLD, 15);
  std::string gen_text =
      "Generation: " + std::to_string(manager.current_generation);
  std::string alive_text =
      "Alive: " + std::to_string(manager.alive_cars_count) + " / " +
      std::to_string(cars.size());
  std::string score_text =
      "Best Score: " + std::to_string(static_cast<int>(best_score));

  fl_draw(gen_text.c_str(), 35, 535);
  fl_draw(alive_text.c_str(), 35, 568);
  fl_draw(score_text.c_str(), 35, 601);

  // Подсказка по управлению внизу панели
  fl_color(fl_rgb_color(150, 160, 175));
  fl_font(FL_HELVETICA, 12);
  fl_draw("LMB drag: Draw closed track", 25, 665);
  fl_draw("RMB drag: Erase walls", 25, 685);

  fl_line_style(0);
}