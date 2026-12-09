#pragma once

#include <array>

// Настройки уровня: ограничение скорости и десять весов двух нейронов.
struct LevelInfo {
  const char *name;
  const char *difficulty;
  const char *description;
  double opponentMaxSpeed;
  std::array<float, 5> steering;
  std::array<float, 5> throttle;
};

inline constexpr std::array<LevelInfo, 5> levels{{
    {"Rookie Oval",
     "EASY",
     "Gentle turns and slow AI",
     2.6,
     {-1.5f, -1.4f, 0, 1.4f, 1.5f},
     {0, 0, 0, 0, 0}},
    {"Pro Circuit",
     "MEDIUM",
     "Changing curvature",
     4.0,
     {-1.5f, -2.5f, 0, 2.5f, 1.5f},
     {0, 0, .35f, 0, 0}},
    // Веса заранее подобраны поиском с мутациями.
    {"Snake",
     "HARD",
     "Fast AI and alternating turns",
     3.6,
     {0.95168501f, -10.769245f, 5.7533469f, 4.3990312f, 6.283917f},
     {0.51803648f, 0.57351333f, 6.33952f, -5.6007681f, -1.3232915f}},
    // Скорость снижена, чтобы у игрока оставался шанс на победу.
    {"Hairpins",
     "IMPOSSIBLE",
     "Fast AI and tight bends",
     3.8,
     {6.0895576f, -11.518297f, 4.0311236f, 7.36447f, 2.8114281f},
     {0.90870839f, 7.7024856f, 2.3085737f, -9.331049f, -4.3643608f}},
    {"Custom Track",
     "CUSTOM",
     "Draw your own loop",
     3.2,
     {-1.5f, -2.5f, 0, 2.5f, 1.5f},
     {0, 0, 0, 0, 0}},
}};
inline constexpr int customLevel = int(levels.size()) - 1;
inline constexpr bool validLevel(int level) {
  return level >= 0 && level <= customLevel;
}
