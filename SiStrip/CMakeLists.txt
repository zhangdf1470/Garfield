cmake_minimum_required(VERSION 3.12 FATAL_ERROR)
project(Silicon)
if(NOT TARGET Garfield::Garfield)
  find_package(Garfield REQUIRED)
endif()

# ---Build executable------------------------------------------------------------
add_executable(sistrip SiStrip.cxx)
target_link_libraries(sistrip Garfield::Garfield)

add_executable(sistrip_movie SiStrip_Movie.cxx)
target_link_libraries(sistrip_movie Garfield::Garfield)
