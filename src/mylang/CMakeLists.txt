cmake_minimum_required(VERSION 3.16)

project(mylang CXX)

file(GLOB_RECURSE LIBRARY_HEADERS "*.hpp")
file(GLOB_RECURSE LIBRARY_SOURCES "*.cpp")

add_library(mylang STATIC ${LIBRARY_HEADERS} ${LIBRARY_SOURCES})
target_include_directories(mylang PUBLIC ${CMAKE_SOURCE_DIR}/src)

set_target_properties(mylang PROPERTIES LINKER_LANGUAGE CXX)
