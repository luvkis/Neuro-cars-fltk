#include "SimulationWindow.h"
#include <string>

SimulationWindow::SimulationWindow(int w, int h, const char *title)
    : Fl_Double_Window(w, h, title) {
  this->resizable(this);
  manager.init(quantity_cars);
  manager.loadBestBrain("best_brain.txt");
  Fl::add_timeout(1.0 / 60.0, timer_cb, this);
}

void SimulationWindow::eraseTrack(double mx, double my) {
  for (int i = track.size() - 1; i >= 0; i--) {
    double d1 = std::sqrt((mx - track[i].start.x) * (mx - track[i].start.x) +
                          (my - track[i].start.y) * (my - track[i].start.y));
    double d2 = std::sqrt((mx - track[i].end.x) * (mx - track[i].end.x) +
                          (my - track[i].end.y) * (my - track[i].end.y));

    if (d1 <= eraser_radius || d2 <= eraser_radius) {
      track.erase(track.begin() + i);
      is_closed = false;
    }
  }
  car_spawned = false;
}

bool SimulationWindow::addTrackSegment(double x1, double y1, double x2,
                                       double y2) {
  dx = x2 - x1;
  dy = y2 - y1;
  distance = std::sqrt(dx * dx + dy * dy);
  if (distance > 0) {
    nx = (-1 * dy) / distance;
    ny = dx / distance;

    dir_x = ny;
    dir_y = (-1) * nx;

    if (has_last_dir) {
      dot = last_dir_x * dir_x + last_dir_y * dir_y;
      if (dot < max_angular) {
        return false;
      }
    }

    new_left = {x2 + nx * track_width, y2 + ny * track_width};
    new_right = {x2 - nx * track_width, y2 - ny * track_width};
    if (!has_last_points) {
      track.push_back({{x1 + (nx * track_width), y1 + (ny * track_width)},
                       {x2 + (nx * track_width), y2 + (ny * track_width)}});
      track.push_back({{x1 - (nx * track_width), y1 - (ny * track_width)},
                       {x2 - (nx * track_width), y2 - (ny * track_width)}});

      segment_count += 1;
      first_center = {x1, y1};
      first_left = {x1 + (nx * track_width), y1 + (ny * track_width)};
      first_right = {x1 - (nx * track_width), y1 - (ny * track_width)};
    } else {
      track.push_back({last_left, new_left});
      track.push_back({last_right, new_right});
      segment_count += 1;
    }

    last_left = new_left;
    last_right = new_right;
    has_last_points = true;

    last_dir_x = dir_x;
    last_dir_y = dir_y;
    has_last_dir = true;

    return true;
  }
  return false;
}

int SimulationWindow::handle(int event) {
  int mouse_x = Fl::event_x();
  int mouse_y = Fl::event_y();
  bool is_out_of_board =
      (mouse_x <= max_draw_left) || (mouse_y <= max_draw_other) ||
      (mouse_y >= h() - max_draw_other) || (mouse_x >= w() - max_draw_other);

  if (event == FL_PUSH && Fl::event_x() <= len_work_zone) {
    return Fl_Double_Window::handle(event);
  }
  if (event == FL_PUSH && Fl::event_button() == FL_LEFT_MOUSE) {
    if (is_out_of_board)
      return 1;
    is_drawing = true;
    track.clear();
    is_closed = false;
    is_running = false;
    car_spawned = false;
    start_x = Fl::event_x();
    start_y = Fl::event_y();
    end_x = start_x;
    end_y = start_y;
    redraw();
    return 1;
  } else if (event == FL_PUSH && Fl::event_button() == FL_RIGHT_MOUSE) {
    is_erasing = true;
    eraseTrack(Fl::event_x(), Fl::event_y());
    redraw();
    return 1;
  } else if (event == FL_DRAG && is_drawing) {
    if (is_out_of_board)
      return 1;
    end_x = Fl::event_x();
    end_y = Fl::event_y();
    distance = std::sqrt((end_x - start_x) * (end_x - start_x) +
                         (end_y - start_y) * (end_y - start_y));
    dist_to_start =
        std::sqrt((end_x - first_center.x) * (end_x - first_center.x) +
                  (end_y - first_center.y) * (end_y - first_center.y));

    if (segment_count >= 4 && dist_to_start <= min_dist_start) {
      track.push_back({last_left, first_left});
      track.push_back({last_right, first_right});
      is_closed = true;
      is_drawing = false;
      has_last_points = false;
      has_last_dir = false;
      segment_count = 0;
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
    eraseTrack(Fl::event_x(), Fl::event_y());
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

void SimulationWindow::start_btn_cb(Fl_Widget *w, void *data) {
  SimulationWindow *win = static_cast<SimulationWindow *>(data);
  if (win != nullptr) {
    if (win->is_closed && win->track.size() >= 2) {
      win->cars.clear();
      win->car_spawned = true;

      double base_x = (win->track[0].start.x + win->track[1].start.x) / 2.0;
      double base_y = (win->track[0].start.y + win->track[1].start.y) / 2.0;
      double start_angle =
          std::atan2(win->track[0].end.y - win->track[0].start.y,
                     win->track[0].end.x - win->track[0].start.x);

      for (int i = 0; i < quantity_cars; ++i) {
        double offset_x = (rand() % spawn_rand) - var;
        double offset_y = (rand() % spawn_rand) - var;
        win->cars.emplace_back(base_x + offset_x, base_y + offset_y,
                               start_angle, 2.0);
      }

      win->is_running = true;
      win->redraw();
    } else {
      std::cout << "Draw a closed track first!" << std::endl;
    }
  }
}

void SimulationWindow::timer_cb(void *data) {
  SimulationWindow *win = static_cast<SimulationWindow *>(data);
  if (win) {
    win->updateSimulation();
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

    float steer = manager.getBrain(i).think(s0, s1, s2, s3, s4);
    cars[i].applySteering(steer);
    cars[i].update(track);

    if (!cars[i].is_alive) {
      manager.getBrain(i).fitness = static_cast<float>(cars[i].score);
      manager.carCrashed();
    }
  }

  // Если поколение сменилось — возвращаем машинки на старт
  if (manager.current_generation > prev_gen) {
    double base_x = (track[0].start.x + track[1].start.x) / 2.0;
    double base_y = (track[0].start.y + track[1].start.y) / 2.0;
    double start_angle = std::atan2(track[0].end.y - track[0].start.y,
                                    track[0].end.x - track[0].start.x);

    cars.clear();
    for (int i = 0; i < quantity_cars; ++i) {
      double offset_x = (rand() % spawn_rand) - var;
      double offset_y = (rand() % spawn_rand) - var;
      cars.emplace_back(base_x + offset_x, base_y + offset_y, start_angle, 2.0);
    }
  }
}

void SimulationWindow::draw() {
  Fl_Double_Window::draw();
  fl_rectf(len_work_zone, 0, w(), h(), fl_rgb_color(76, 130, 74));

  fl_color(FL_BLACK);
  fl_line_style(FL_SOLID, 3);
  fl_line(len_work_zone, 0, len_work_zone, h());
  fl_rect(0, 0, w(), h());

  if (is_closed) {
    fl_color(FL_GRAY);
    for (size_t i = 0; i + 1 < track.size(); i += 2) {
      fl_begin_polygon();
      fl_vertex(track[i].start.x, track[i].start.y);
      fl_vertex(track[i].end.x, track[i].end.y);
      fl_vertex(track[i + 1].end.x, track[i + 1].end.y);
      fl_vertex(track[i + 1].start.x, track[i + 1].start.y);
      fl_end_polygon();
    }
    fl_color(FL_BLACK);
    fl_line_style(FL_SOLID, 4);
    fl_line(track[0].start.x, track[0].start.y, track[1].end.x, track[1].end.y);
  }

  if (car_spawned && is_closed) {
    for (const auto &car : cars) {
      if (!car.is_alive)
        continue;
      fl_color(FL_RED);
      fl_pie(car.position.x - 10, car.position.y - 10, 20, 20, 0, 360);
      fl_color(FL_YELLOW);
      fl_rectf(car.position.x - 5, car.position.y - 5, 10, 10);
    }
  }

  fl_color(FL_BLACK);
  fl_line_style(FL_SOLID, 3);
  for (const auto &wall : track) {
    fl_line(wall.start.x, wall.start.y, wall.end.x, wall.end.y);
  }

  if (is_drawing) {
    fl_color(FL_RED);
    fl_line_style(FL_DOT, 1);
    fl_line(start_x, start_y, end_x, end_y);
  }

  // Статистика на левой панели
  fl_color(FL_BLACK);
  fl_font(FL_HELVETICA_BOLD, 16);
  std::string gen_text =
      "Generation: " + std::to_string(manager.current_generation);
  std::string alive_text = "Alive: " + std::to_string(manager.alive_cars_count);
  fl_draw(gen_text.c_str(), 25, 160);
  fl_draw(alive_text.c_str(), 25, 190);

  fl_line_style(0);
}