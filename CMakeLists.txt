cmake_minimum_required(VERSION 3.10)
project(RecyclingSorter CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(OpenCV REQUIRED)
find_package(Threads REQUIRED)
find_package(X11 REQUIRED)
find_library(PIGPIO_LIB pigpio REQUIRED)

add_executable(recycling_sorter
  source/main.cpp
  source/CBase4618.cpp
  source/CControlPi.cpp
  source/CRecyclingSort.cpp
  source/server.cpp
)

target_include_directories(recycling_sorter PRIVATE header ${OpenCV_INCLUDE_DIRS})
target_link_libraries(recycling_sorter PRIVATE
  ${OpenCV_LIBS} ${PIGPIO_LIB} ${X11_LIBRARIES} Threads::Threads rt)
