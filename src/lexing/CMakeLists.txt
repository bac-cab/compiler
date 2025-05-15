cmake_minimum_required(VERSION 3.16)

project(lexing CXX)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fconstexpr-ops-limit=1000000000")

file(GLOB_RECURSE LIBRARY_HEADERS "*.hpp")
file(GLOB_RECURSE LIBRARY_SOURCES "*.cpp")

add_library(lexing STATIC ${LIBRARY_HEADERS} ${LIBRARY_SOURCES})
target_include_directories(lexing PUBLIC ${CMAKE_SOURCE_DIR}/src)

set_target_properties(lexing PROPERTIES LINKER_LANGUAGE CXX)
