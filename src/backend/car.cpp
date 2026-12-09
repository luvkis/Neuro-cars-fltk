#include "car.h"
#include <array>
#include <cmath>
#include <vector>

Car::Car(double start_x, double start_y, double start_angle,
         double start_speed) {
  position.x = start_x;
  position.y = start_y;
  angle = start_angle;
  speed = start_speed;
}
// Перемещаем машину на один шаг и проверяем пересечение её пути со стенами.
void Car::update(const std::vector<Wall> &walls) {
  if (is_alive) {
    Point old_position = position;

    position.x += speed * std::cos(angle);
    position.y += speed * std::sin(angle);

    for (size_t i = 0; i < walls.size(); ++i) {
      RayHit hit =
          getIntersection(old_position, position, walls[i].start, walls[i].end);
      if (hit.has_hit) {
        is_alive = false;
        position = hit.hit_point;
        break;
      }
    }

    if (is_alive) {
      ++score;
    }
  }
}
// Пять лучей направлены в разные стороны относительно угла машины.
std::vector<Point> Car::getSensorEndPoints() {
  std::vector<Point> endpoints;

  std::array<double, 5> ray_angles = {-1.5708, -0.7854, 0.0, 0.7854, 1.5708};

  for (size_t i = 0; i < ray_angles.size(); ++i) {
    double total_angle = angle + ray_angles[i];

    Point end;
    end.x = position.x + sensor_length * std::cos(total_angle);
    end.y = position.y + sensor_length * std::sin(total_angle);

    endpoints.push_back(end);
  }

  return endpoints;
}
// Решаем A + t(B - A) = C + u(D - C).
// Пересечение лежит на обоих отрезках, когда t и u принадлежат [0, 1].
// Если определитель нулевой, прямые параллельны или совпадают.
RayHit Car::getIntersection(Point A, Point B, Point C, Point D) {
  RayHit result{};
  result.has_hit = false; // по умолчанию мы никуда не врезались
  double determinant =
      (A.x - B.x) * (C.y - D.y) -
      (A.y - B.y) * (C.x - D.x); // определитель матрицы векторов AB, CD

  if (determinant == 0.0) {
    return result;
  }

  double t =
      ((A.x - C.x) * (C.y - D.y) - (A.y - C.y) * (C.x - D.x)) / determinant;
  double u =
      ((A.x - C.x) * (A.y - B.y) - (A.y - C.y) * (A.x - B.x)) / determinant;

  if (t >= 0 && t <= 1 && u >= 0 && u <= 1) {
    result.has_hit = true;

    result.hit_point.x = A.x + t * (B.x - A.x);
    result.hit_point.y = A.y + t * (B.y - A.y);

    double first_cath = result.hit_point.x - A.x;
    double second_cath = result.hit_point.y - A.y;
    result.distance =
        std::sqrt(first_cath * first_cath + second_cath * second_cath);
  }

  return result;
}
// Поворот пропорционален команде руля от игрока или ИИ.
void Car::applySteering(double steer_value) {
  if (is_alive) {
    angle += steer_value * turn_speed;
  }
}
// Для каждого луча ищем ближайшую стену; слишком малая дистанция —
// столкновение.
std::vector<double> Car::getSensorReadings(const std::vector<Wall> &walls) {
  std::vector<Point> endpoints = getSensorEndPoints();
  std::vector<double> readings;
  for (size_t i = 0; i < endpoints.size(); ++i) {
    double min_distance = sensor_length;

    for (size_t j = 0; j < walls.size(); ++j) {
      RayHit hit =
          getIntersection(position, endpoints[i], walls[j].start, walls[j].end);
      if (hit.has_hit && hit.distance < min_distance) {
        min_distance = hit.distance;
      }
    }
    if (min_distance < radius) {
      is_alive = false;
    }
    readings.push_back(min_distance);
  }
  return readings;
}

void Car::setThrottle(double throttle_value) {
  if (is_alive) {
    // Преобразуем [-1..1] в [0..1], затем масштабируем в [min_speed..max_speed]
    double norm = (throttle_value + 1.0) * 0.5;
    if (norm < 0.0) {
      norm = 0.0;
    }
    if (norm > 1.0) {
      norm = 1.0;
    }
    speed = min_speed + norm * (max_speed - min_speed);
  }
}
