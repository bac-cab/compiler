cmake_minimum_required(VERSION 3.16)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(compilers-2025 LANGUAGES CXX C)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -pedantic -std=c++23 -g")
if ("${CMAKE_CXX_COMPILER_ID}" MATCHES "Clang")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fconstexpr-steps=100000000")
elseif ("${CMAKE_CXX_COMPILER_ID}" STREQUAL "GNU")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fconstexpr-ops-limit=100000000")
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS on)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin)
set(CMAKE_INSTALL_LIBDIR ${PROJECT_SOURCE_DIR}/lib)

add_subdirectory(src/util)
add_subdirectory(src/common)
add_subdirectory(src/lexing)
add_subdirectory(src/parsing)
add_subdirectory(src/mylang)
add_subdirectory(src/stdlib)

find_package(LLVM REQUIRED CONFIG)
message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")
include_directories(${LLVM_INCLUDE_DIRS})
add_definitions(${LLVM_DEFINITIONS})
message(STATUS "llvm libs: ${llvm_libs}")
llvm_map_components_to_libnames(llvm_libs core)

target_link_libraries(lexing PUBLIC common util)
target_link_libraries(parsing PUBLIC lexing)
target_link_libraries(mylang PUBLIC parsing LLVM)

target_link_options(mylang PUBLIC -rdynamic)

add_executable(compiler src/main.cpp)
target_link_libraries(compiler PUBLIC mylang)
add_dependencies(compiler stdlib)
target_compile_definitions(compiler PRIVATE MYLANG_STDLIB_PATH="$<TARGET_FILE:stdlib>")

target_compile_options(compiler PRIVATE -fsanitize=address,leak,bounds -g)
target_link_options(compiler PRIVATE -fsanitize=address,leak,bounds)

find_package(GTest REQUIRED)
include_directories(${GTEST_INCLUDE_DIRS})

add_executable(test tests/main.cpp tests/calculator.cpp tests/test_mylang.cpp)
target_link_libraries(test PUBLIC mylang ${GTEST_LIBRARIES})
target_compile_options(test PRIVATE -fsanitize=address,leak,bounds -g)
target_link_options(test PRIVATE -fsanitize=address,leak,bounds)

