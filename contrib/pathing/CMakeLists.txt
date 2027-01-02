# This file is free software; as a special exception the author gives
# unlimited permission to copy and/or distribute it, with or without
# modifications, as long as this notice is preserved.
#
# This program is distributed in the hope that it will be useful, but
# WITHOUT ANY WARRANTY, to the extent permitted by law; without even the
# implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

project(PathingPrepare)

find_package(Threads REQUIRED)

add_executable(PathingPrepare src/PrepareClient.cpp builder/src/Disk.cpp)
target_include_directories(PathingPrepare PRIVATE ${CMAKE_SOURCE_DIR}/dep/libmpq ${CMAKE_CURRENT_SOURCE_DIR})
if(UNIX)
  find_package(ZLIB REQUIRED)
  target_link_libraries(PathingPrepare libmpq bz2 ${ZLIB_LIBRARIES} Threads::Threads)
else()
  target_link_libraries(PathingPrepare libmpq bz2 zlib Threads::Threads)
endif()
set_target_properties(PathingPrepare PROPERTIES FOLDER Extractors CXX_STANDARD 14 CXX_STANDARD_REQUIRED ON)

# The library that makes the files, and its program
add_subdirectory(builder)

install(TARGETS PathingPrepare DESTINATION ${BIN_DIR}/Extractors)
install(PROGRAMS generate_pathing.py generate_pathing.sh DESTINATION ${BIN_DIR}/Extractors)
