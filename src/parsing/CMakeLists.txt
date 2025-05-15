cmake_minimum_required(VERSION 3.16)

project(parsing CXX)

file(GLOB_RECURSE LIBRARY_HEADERS "*.hpp")
file(GLOB_RECURSE LIBRARY_SOURCES "*.cpp")

add_library(parsing STATIC ${LIBRARY_HEADERS} ${LIBRARY_SOURCES})
target_include_directories(parsing PUBLIC ${CMAKE_SOURCE_DIR}/src)

set_target_properties(parsing PROPERTIES LINKER_LANGUAGE CXX)
