cmake_minimum_required(VERSION 3.16)
project(sattrack VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(SATTRACK_BUILD_TESTS "Build unit tests" ON)
option(SATTRACK_BUILD_APPS "Build demo applications" ON)

add_library(sattrack
  src/timeutil.cpp
  src/tle.cpp
  src/kepler.cpp
  src/propagator.cpp
  src/frames.cpp
  src/passes.cpp
)
target_include_directories(sattrack PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)

if(MSVC)
  target_compile_options(sattrack PRIVATE /W4 /permissive-)
  target_compile_definitions(sattrack PUBLIC _CRT_SECURE_NO_WARNINGS)
else()
  target_compile_options(sattrack PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(SATTRACK_BUILD_APPS)
  add_executable(sattrack_demo apps/sattrack_demo.cpp)
  target_link_libraries(sattrack_demo PRIVATE sattrack)
endif()

if(SATTRACK_BUILD_TESTS)
  enable_testing()
  add_executable(sattrack_tests
    tests/test_main.cpp
    tests/test_time.cpp
    tests/test_tle.cpp
    tests/test_kepler.cpp
    tests/test_frames.cpp
    tests/test_propagator.cpp
  )
  target_link_libraries(sattrack_tests PRIVATE sattrack)
  target_compile_definitions(sattrack_tests PRIVATE
    SATTRACK_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../data")
  add_test(NAME sattrack_tests COMMAND sattrack_tests)
endif()

install(TARGETS sattrack ARCHIVE DESTINATION lib LIBRARY DESTINATION lib)
install(DIRECTORY include/ DESTINATION include)
if(SATTRACK_BUILD_APPS)
  install(TARGETS sattrack_demo RUNTIME DESTINATION bin)
endif()
