#include "SimulationWindow.h"
#include "TrackDrawing.h"

#include <algorithm>
#include <cmath>

int SimulationWindow::handle(int event) {
  if (event == FL_FOCUS) {
    return 1;
  }
  if (event == FL_UNFOCUS) {
    // Сбрасываем клавиши при потере фокуса, чтобы газ не залипал.
    game.input = {};
    return 1;
  }
  if (event == FL_KEYDOWN || event == FL_SHORTCUT) {
    int key = Fl::event_key();
    if (key == FL_F + 11 || (key == FL_Escape && fullscreen_active())) {
      toggleFullscreen();
      return 1;
    }
  }
  if (game.mode == Game::Mode::Play &&
      (event == FL_KEYDOWN || event == FL_KEYUP || event == FL_SHORTCUT)) {
    const bool down = event != FL_KEYUP;
    const int k = Fl::event_key();
    bool *key = nullptr;
    if (k == FL_Left || k == 'a' || k == 'A') {
      key = &game.input.left;
    } else if (k == FL_Right || k == 'd' || k == 'D') {
      key = &game.input.right;
    } else if (k == FL_Up || k == 'w' || k == 'W') {
      key = &game.input.up;
    } else if (k == FL_Down || k == 's' || k == 'S') {
      key = &game.input.down;
    }
    if (key) {
      if (down && game.race.state == Race::State::Ready && game.track.valid()) {
        startGame();
      }
      *key = down;
      return 1;
    }
  }

  // Координаты мыши переводятся из окна в неизменные координаты мира.
  FieldView view(w(), h());
  Point p = view.world({double(Fl::event_x()), double(Fl::event_y())});
  auto clampPoint = [&](Point point) {
    return Point{std::clamp(point.x, double(panel + 35), double(width - 35)),
                 std::clamp(point.y, 35.0, double(height - 35))};
  };
  if (event == FL_PUSH && Fl::event_x() > panel) {
    focusGame();
    if (game.level == customLevel && !game.active() &&
        Fl::event_button() == FL_LEFT_MOUSE && p.x > panel + 35 &&
        p.x < width - 35 && p.y > 35 && p.y < height - 35) {
      drawing = true;
      drawingPoints = {p};
      message.clear();
      redraw();
    }
    return 1;
  }
  if (event == FL_DRAG && drawing) {
    p = clampPoint(p);
    trackDrawing::append(drawingPoints, p);
    redraw();
    return 1;
  }
  if (event == FL_RELEASE && drawing) {
    drawing = false;
    p = clampPoint(p);
    trackDrawing::append(drawingPoints, p, true);
    // Бэкенд замыкает и проверяет трассу; виджет не строит стены сам.
    if (game.setCustom(drawingPoints, message)) {
      message = "Track closed. Press START.";
    }
    drawingPoints.clear();
    syncControls();
    return 1;
  }
  return Fl_Double_Window::handle(event);
}
