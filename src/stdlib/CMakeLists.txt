cmake_minimum_required(VERSION 3.16)

project(parsing CXX)

file(GLOB_RECURSE LIBRARY_HEADERS "*.hpp")
file(GLOB_RECURSE LIBRARY_SOURCES "*.cpp")

add_library(stdlib STATIC ${LIBRARY_HEADERS} ${LIBRARY_SOURCES})
target_include_directories(stdlib PUBLIC ${CMAKE_SOURCE_DIR}/src)

install(
    TARGETS stdlib
    LIBRARY DESTINATION lib
)

set_target_properties(stdlib PROPERTIES LINKER_LANGUAGE CXX)
