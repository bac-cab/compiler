cmake_minimum_required(VERSION 3.16)

project(util CXX)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")

file(GLOB_RECURSE LIBRARY_HEADERS "*.hpp")
file(GLOB_RECURSE LIBRARY_SOURCES "*.cpp")

add_library(util ${LIBRARY_HEADERS} ${LIBRARY_SOURCES})
target_include_directories(util PUBLIC ${CMAKE_SOURCE_DIR}/src)

set_target_properties(util PROPERTIES LINKER_LANGUAGE CXX)
