cmake_minimum_required(VERSION 3.16)

project(common CXX)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")

file(GLOB_RECURSE LIBRARY_HEADERS "*.hpp")
file(GLOB_RECURSE LIBRARY_SOURCES "*.cpp")

add_library(common ${LIBRARY_HEADERS} ${LIBRARY_SOURCES})
target_include_directories(common PUBLIC ${CMAKE_SOURCE_DIR}/src)

set_target_properties(common PROPERTIES LINKER_LANGUAGE CXX)
