cmake_minimum_required(VERSION 3.12 FATAL_ERROR)
project(Silicon)
if(NOT TARGET Garfield::Garfield)
  find_package(Garfield REQUIRED)
endif()

# ---Build executable------------------------------------------------------------
add_executable(sipad SiPad.cxx)
target_link_libraries(sipad Garfield::Garfield)

add_executable(sipad_movie SiPad_Movie.cxx)
target_link_libraries(sipad_movie Garfield::Garfield)
