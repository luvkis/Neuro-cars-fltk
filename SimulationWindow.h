#pragma once

#include <FL/Fl.H>
#include <FL/FL_Double_Window.H>
#include <FL/fl_draw.H>
#include <FL/Fl_Button.H>
#include <vector>
#include <cmath>
#include <iostream>
#include <cstdlib>

//#include "ai_brain.h"
#include "car.h"
#include "constants.h"


class SimulationWindow : public Fl_Double_Window {
public:

struct Point {
    double x, y;
};

struct Wall {
    Point start;
    Point end;
};

bool has_last_points = false, has_last_dir = false;
bool is_drawing = false, is_running = false, is_erasing = false, is_closed = false;
bool car_spawned = false;

double start_x = 0, start_y = 0, end_x = 0, end_y = 0;
double dir_x, dir_y, last_dir_x, last_dir_y;

double  distance , dot, dist_to_start;
double dx, dy, nx, ny, car_x, car_y;

Point last_left, last_right, new_left, new_right;
Point first_left, first_right, first_center;

int segment_count = 0;

//EvolutionManager manager;
std::vector<Car> cars;
std::vector<Wall> track;

SimulationWindow(int w, int h, const char* title);

void eraseTrack(double mx, double my);
bool addTrackSegment (double x1, double y1, double x2, double y2);

int handle(int event) override;
void draw() override;

static void start_btn_cb(Fl_Widget* w, void* data);
};