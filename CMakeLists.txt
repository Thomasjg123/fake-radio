cmake_minimum_required(VERSION 3.10)
project(RadioSim LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include directories
include_directories(
    include
    external/eigen
    external/kissfft
    external
)

# Find ncurses
find_package(Curses REQUIRED)
include_directories(${CURSES_INCLUDE_DIR})

# Source files
set(SOURCES
    src/main.cpp
    src/virtual_air.cpp
    src/station.cpp
    src/receiver.cpp
    src/audio_utils.cpp
    external/kissfft/kiss_fft.c
    external/kissfft/kiss_fftr.c
)

add_executable(radio_sim ${SOURCES})
target_link_libraries(radio_sim ${CURSES_LIBRARIES})

add_executable(debug_sim 
    src/debug_sim.cpp
    src/virtual_air.cpp
    src/station.cpp
    src/receiver.cpp
    src/audio_utils.cpp
    external/kissfft/kiss_fft.c
    external/kissfft/kiss_fftr.c
)
target_link_libraries(debug_sim ${CURSES_LIBRARIES})
