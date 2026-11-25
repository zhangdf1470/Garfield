cmake_minimum_required(VERSION 3.12 FATAL_ERROR)
project(Silicon)
if(NOT TARGET Garfield::Garfield)
  find_package(Garfield REQUIRED)
endif()

# ---Build executable------------------------------------------------------------
add_executable(lgad LGAD.cxx)
target_link_libraries(lgad Garfield::Garfield)

add_executable(lgad_movie LGAD_Movie.cxx)
target_link_libraries(lgad_movie Garfield::Garfield)
