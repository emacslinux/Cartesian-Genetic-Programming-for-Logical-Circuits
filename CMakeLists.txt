cmake_minimum_required(VERSION 3.15)
project(cgp CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# default to an optimized build, the pi example takes a while even with one
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(MSVC)
  # 4267/4244 = "size_t to int, possible loss of data". not with lists this small
  add_compile_options(/W3 /wd4267 /wd4244)
  # and MSVC wants the _s version of every C function. no thanks
  add_definitions(-D_CRT_SECURE_NO_WARNINGS)
else()
  add_compile_options(-Wall)
endif()

# MinGW: link statically, so the exes run without MinGW's dlls on the PATH
if(MINGW)
  set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static")
endif()

add_library(cgp STATIC
  cgp/common.cpp
  cgp/model.cpp
  cgp/plotter.cpp
)
target_include_directories(cgp PUBLIC cgp)

add_executable(example_pi examples/example_pi.cpp)
target_link_libraries(example_pi cgp)

add_executable(example_sym examples/example_sym.cpp)
target_link_libraries(example_sym cgp)
