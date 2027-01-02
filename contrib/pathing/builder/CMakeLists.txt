# This file is free software; as a special exception the author gives
# unlimited permission to copy and/or distribute it, with or without
# modifications, as long as this notice is preserved.
#
# This program is distributed in the hope that it will be useful, but
# WITHOUT ANY WARRANTY, to the extent permitted by law; without even the
# implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

# The library "pathing" (Pathing.h) and the program PathingBuilder on top of it. Part of contrib/pathing, and a project of
# its own besides: it needs nothing but a C++14 compiler.
cmake_minimum_required(VERSION 3.10)
project(PathingBuilder CXX)

# The last bits of every sum are in the files, and a build without optimization takes many times as long.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Threads REQUIRED)

file(GLOB PATHING_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
add_library(pathing STATIC Pathing.cpp ${PATHING_SOURCES})
target_include_directories(pathing PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../src/shared)
target_link_libraries(pathing PUBLIC Threads::Threads)
# The project's flags may allow faster maths. Here that would change the output.
if(MSVC)
  target_compile_options(pathing PRIVATE /fp:precise)
else()
  target_compile_options(pathing PRIVATE -fno-fast-math -ffp-contract=off)
  # The old floating point unit that 32 bit programs use by default rounds otherwise.
  if(CMAKE_SIZEOF_VOID_P EQUAL 4 AND CMAKE_SYSTEM_PROCESSOR MATCHES "86|AMD64")
    target_compile_options(pathing PRIVATE -msse2 -mfpmath=sse)
  endif()
endif()

add_executable(PathingBuilder CommandLine.cpp)
target_link_libraries(PathingBuilder pathing)
set_target_properties(pathing PathingBuilder PROPERTIES CXX_STANDARD 14 CXX_STANDARD_REQUIRED ON FOLDER Extractors)

# On its own it has no such place. It has to be said here: before CMake 3.13 no other folder can do it.
if(BIN_DIR)
  install(TARGETS PathingBuilder DESTINATION ${BIN_DIR}/Extractors)
endif()
