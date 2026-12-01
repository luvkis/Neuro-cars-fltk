cmake_minimum_required(VERSION 3.15)
project(FLTK_Test)


include(FetchContent)
FetchContent_Declare(
  fltk
  URL https://github.com/fltk/fltk/archive/refs/tags/release-1.3.9.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(fltk)


add_executable(main main.cpp)


target_link_libraries(main PRIVATE fltk)


target_include_directories(main PRIVATE 
    ${fltk_SOURCE_DIR} 
    ${fltk_BINARY_DIR}
)