cmake_minimum_required(VERSION 3.15)
project(NeuroRacing LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(neuro_backend
  src/backend/car.cpp
  src/backend/ai_brain.cpp
  src/backend/evolution.cpp
  src/backend/brain_storage.cpp
  src/backend/track.cpp
  src/backend/race.cpp
  src/backend/training.cpp
  src/backend/game.cpp
)
target_include_directories(neuro_backend PUBLIC src/backend)

# Один небольшой набор проверок бэкенда.
enable_testing()
add_executable(backend_test tests/backend_test.cpp)
target_link_libraries(backend_test PRIVATE neuro_backend)
add_test(NAME backend_test COMMAND backend_test)

option(NEURO_BUILD_GUI "Build FLTK game" ON)
if(NEURO_BUILD_GUI)
  if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
  endif()
  include(FetchContent)
  set(OPTION_USE_SYSTEM_ZLIB ON CACHE BOOL "Use system zlib")
  set(OPTION_USE_SYSTEM_LIBPNG ON CACHE BOOL "Use system png")
  set(OPTION_BUILD_TEST OFF CACHE BOOL "Disable FLTK tests")
  FetchContent_Declare(fltk URL https://github.com/fltk/fltk/archive/refs/tags/release-1.3.9.zip)
  FetchContent_MakeAvailable(fltk)
  add_executable(main
    src/frontend/main.cpp
    src/frontend/LevelPicker.cpp
    src/frontend/SimulationWindow.cpp
    src/frontend/SimulationInput.cpp
    src/frontend/SimulationControls.cpp
    src/frontend/SimulationRender.cpp
  )
  target_link_libraries(main PRIVATE fltk neuro_backend)
  target_include_directories(main PRIVATE ${fltk_SOURCE_DIR} ${fltk_BINARY_DIR} src/frontend)
  if(APPLE)
    target_link_libraries(main PRIVATE "-framework Cocoa" "-framework ApplicationServices" "-framework CoreText")
  endif()
endif()
