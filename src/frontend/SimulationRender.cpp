#include "SimulationWindow.h"
#include "TrackDrawing.h"
#include <cmath>

void SimulationWindow::drawCar(const Car &car, bool is_player, bool is_leader,
                               bool finished) {
  FieldView view(w(), h());
  double cx = car.position.x;
  double cy = car.position.y;
  double ca = std::cos(car.angle);
  double sa = std::sin(car.angle);

  // Поворот локальных координат кузова и перенос в центр машины.
  auto rot = [&](double lx, double ly) -> Point {
    return view.screen({cx + lx * ca - ly * sa, cy + lx * sa + ly * ca});
  };

  Point p1 = rot(-9, -5);
  Point p2 = rot(5, -5);
  Point p3 = rot(10, -3);
  Point p4 = rot(10, 3);
  Point p5 = rot(5, 5);
  Point p6 = rot(-9, 5);

  if (finished) {
    fl_color(fl_rgb_color(65, 220, 150));
  } else if (is_player) {
    fl_color(fl_rgb_color(46, 204, 113));
  } else if (!car.is_alive) {
    fl_color(fl_rgb_color(95, 100, 110));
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

void SimulationWindow::draw() {
  Fl_Double_Window::draw();
  FieldView view(w(), h());
  const auto &track = game.track;
  bool play = game.mode == Game::Mode::Play;
  auto line = [&](Point a, Point b) {
    a = view.screen(a);
    b = view.screen(b);
    fl_line(int(a.x), int(a.y), int(b.x), int(b.y));
  };
  auto vertex = [&](Point p) {
    p = view.screen(p);
    fl_vertex(p.x, p.y);
  };
  auto label = [&](const char *text, Point p) {
    p = view.screen(p);
    fl_draw(text, int(p.x), int(p.y));
  };
  auto stroke = [&](int style, int size) {
    fl_line_style(style, std::max(1, int(std::round(size * view.scale))));
  };

  fl_push_clip(panel, 0, w() - panel, h());
  fl_rectf(panel, 0, w() - panel, h(), fl_rgb_color(39, 78, 51));
  auto corner = view.screen({panel, 0});
  fl_rectf(int(corner.x), int(corner.y), int((width - panel) * view.scale),
           int(height * view.scale), fl_rgb_color(65, 117, 70));

  // Закрашиваем участки дороги между парами стен.
  if (track.valid()) {
    fl_color(fl_rgb_color(70, 70, 70));
    for (size_t i = 0; i < track.walls.size(); i += 2) {
      auto a = track.walls[i], b = track.walls[i + 1];
      fl_begin_polygon();
      vertex(a.start);
      vertex(a.end);
      vertex(b.end);
      vertex(b.start);
      fl_end_polygon();
    }
    fl_color(FL_WHITE);
    stroke(FL_SOLID, 2);
    for (auto wall : track.walls)
      line(wall.start, wall.end);
    auto gate = track.gate(0);
    stroke(FL_SOLID, 6);
    line(gate.start, gate.end);
    fl_color(FL_BLACK);
    for (int i = 0; i < 10; ++i) {
      auto point = [&](double t) {
        return Point{gate.start.x + (gate.end.x - gate.start.x) * t,
                     gate.start.y + (gate.end.y - gate.start.y) * t};
      };
      line(point(i / 10.0), point((i + .5) / 10.0));
    }
    fl_line_style(0);

    const auto &cars = game.cars();
    if (play && cars.size() == 2) {
      drawCar(cars[1], false, true, false);
      drawCar(cars[0], true, false, false);
      fl_font(FL_HELVETICA_BOLD, 13);
      fl_color(FL_WHITE);
      label("YOU", {cars[0].position.x - 14, cars[0].position.y - 13});
      fl_color(fl_rgb_color(255, 215, 70));
      label("AI", {cars[1].position.x - 7, cars[1].position.y + 24});
    } else if (!play) {
      for (size_t i = 0; i < cars.size(); ++i)
        drawCar(cars[i], false, false,
                game.training.progress[i].finished(track));
    }
    if (game.level == customLevel && !game.active() && !drawing) {
      fl_color(FL_WHITE);
      fl_font(FL_HELVETICA, 14);
      fl_draw("Drag to redraw or use Clear custom track", panel + 15, 24);
    }
    if (play &&
        (game.race.state == Race::State::Countdown || game.race.ended())) {
      auto center = view.screen({625, 400});
      int bw = std::min(350, w() - panel - 20);
      int x = int(center.x) - bw / 2, y = int(center.y) - 50;
      fl_rectf(x, y, bw, 100, FL_BACKGROUND_COLOR);
      fl_color(FL_BLACK);
      fl_rect(x, y, bw, 100);
      fl_font(FL_HELVETICA_BOLD, 24);
      std::string headline =
          game.race.state == Race::State::Countdown
              ? std::to_string((game.race.countdown + 59) / 60)
          : game.race.state == Race::State::Won ? "You win!"
                                                : "Race lost";
      fl_draw(headline.c_str(), x, y + 5, bw, 45, FL_ALIGN_CENTER);
      fl_font(FL_HELVETICA, 14);
      const char *text = "Hold W or Up to accelerate";
      if (game.race.ended()) {
        switch (game.race.reason) {
        case Race::Reason::PlayerFinished:
          text = "You finished first!";
          break;
        case Race::Reason::OpponentFinished:
          text = "AI finished first.";
          break;
        case Race::Reason::Crash:
          text = "You hit a wall.";
          break;
        case Race::Reason::Timeout:
          text = "Time is up.";
          break;
        default:
          break;
        }
      }
      fl_draw(text, x, y + 50, bw, 40, FL_ALIGN_CENTER);
    }
  } else if (!drawing) {
    fl_color(FL_WHITE);
    fl_font(FL_HELVETICA_BOLD, 20);
    fl_draw("Draw your track", panel, h() / 2 - 40, w() - panel, 35,
            FL_ALIGN_CENTER);
    fl_font(FL_HELVETICA, 14);
    fl_draw("Draw a loop. The start point attracts the end.", panel, h() / 2,
            w() - panel, 30, FL_ALIGN_CENTER);
  }
  if (drawing && !drawingPoints.empty()) {
    fl_color(fl_rgb_color(115, 170, 115));
    stroke(FL_SOLID, int(2 * roadHalfWidth - 2));
    for (size_t i = 1; i < drawingPoints.size(); ++i)
      line(drawingPoints[i - 1], drawingPoints[i]);
    fl_color(FL_WHITE);
    stroke(FL_SOLID, 2);
    for (size_t i = 1; i < drawingPoints.size(); ++i)
      line(drawingPoints[i - 1], drawingPoints[i]);
    fl_line_style(0);
    // Маленькая отметка начала вместо вспомогательной линии.
    Point start = view.screen(drawingPoints.front());
    const int r = std::max(3, int(6 * view.scale));
    fl_color(trackDrawing::closed(drawingPoints) ? FL_GREEN : FL_WHITE);
    fl_pie(int(start.x) - r, int(start.y) - r, 2 * r, 2 * r, 0, 360);
  }
  fl_pop_clip();
  fl_line_style(0);

  fl_color(FL_FOREGROUND_COLOR);
  fl_font(FL_HELVETICA_BOLD, 15);
  if (play) {
    fl_draw("One lap race", 15, 270);
    fl_font(FL_HELVETICA, 14);
    const char *status = "Ready to race";
    switch (game.race.state) {
    case Race::State::Countdown:
      status = "Get ready";
      break;
    case Race::State::Running:
      status = "Racing";
      break;
    case Race::State::Won:
      status = "You win!";
      break;
    case Race::State::Lost:
      status = "Race lost";
      break;
    default:
      break;
    }
    fl_draw(track.valid() ? status : "Draw a track first", 15, 294);
    if (track.valid() && game.race.progress.size() == 2) {
      for (int i = 0; i < 2; ++i) {
        int pct =
            int(100 * game.race.progress[i].passed / track.centers.size());
        fl_draw((std::string(i ? "AI: " : "You: ") + std::to_string(pct) + "%")
                    .c_str(),
                15, 324 + i * 24);
      }
      fl_draw(("Time: " + std::to_string(game.race.ticks / 60) + " s").c_str(),
              15, 378);
      fl_draw(("Speed: " + std::to_string(int(game.race.cars[0].speed * 60)) +
               " px/s")
                  .c_str(),
              15, 402);
    }
    fl_font(FL_HELVETICA_BOLD, 14);
    fl_draw("Controls", 15, 448);
    fl_font(FL_HELVETICA, 14);
    fl_draw("W / Up: accelerate", 15, 474);
    fl_draw("S / Down: brake", 15, 498);
    fl_draw("A D / arrows: steer", 15, 522);
    fl_draw("Green = you, Gold = AI", 15, 546);
  } else {
    const auto &a = game.training;
    fl_draw("Neuroevolution", 15, 439);
    fl_font(FL_HELVETICA, 14);
    fl_draw(("Generation: " + std::to_string(a.manager.current_generation + 1))
                .c_str(),
            15, 464);
    fl_draw(("Driving: " +
             std::to_string(a.cars.empty() ? 0 : a.manager.alive_cars_count) +
             " / " + std::to_string(a.cars.size()))
                .c_str(),
            15, 487);
    fl_draw(("Finished this lap: " + std::to_string(a.finished(track))).c_str(),
            15, 510);
    fl_draw(
        ("Finished last generation: " + std::to_string(a.lastFinished)).c_str(),
        15, 533);
    fl_draw("Green = finished, Gray = crashed", 15, 556);
  }
  if (!message.empty()) {
    fl_font(FL_HELVETICA, 13);
    fl_draw(message.c_str(), 15, 574, 220, 60, FL_ALIGN_LEFT | FL_ALIGN_WRAP);
  }
}
