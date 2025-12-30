cmake_minimum_required(VERSION 4.0)
project(icing VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(TARGET_NAME ${PROJECT_NAME})
set(TEST_TARGET_NAME ${PROJECT_NAME}_test)
set(BENCH_TARGET_NAME ${PROJECT_NAME}_bench)
set(INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")

set(HEADERS
  "include/icing/tagged_union.hpp")

set(GCC_OPTIONS -Wall -Wextra -Wpedantic -Wconversion -fmax-errors=1)
set(CLANG_OPTIONS -Wall -Wextra -Wpedantic -ferror-limit=1)

set(COMPILE_OPTIONS
  $<$<CXX_COMPILER_ID:GNU>:${GCC_OPTIONS}>
  $<$<CXX_COMPILER_ID:Clang>:${CLANG_OPTIONS}>)

find_package(doctest CONFIG REQUIRED)
find_package(nanobench CONFIG REQUIRED)
set(LIBRARIES)
set(TEST_LIBRARIES ${LIBRARIES} doctest::doctest)
set(BENCH_LIBRARIES ${LIBRARIES} doctest::doctest nanobench::nanobench)

include(CTest)
enable_testing()

add_executable(${TEST_TARGET_NAME} test/test.cpp)
target_sources(${TEST_TARGET_NAME} PRIVATE ${HEADERS})
target_include_directories(${TEST_TARGET_NAME} PRIVATE ${INCLUDE_DIR})
target_compile_options(${TEST_TARGET_NAME} PRIVATE ${COMPILE_OPTIONS})
target_link_libraries(${TEST_TARGET_NAME} PRIVATE ${TEST_LIBRARIES})
add_test(NAME ${TEST_TARGET_NAME} COMMAND ${TEST_TARGET_NAME})

add_executable(${BENCH_TARGET_NAME} bench/bench.cpp)
target_sources(${BENCH_TARGET_NAME} PRIVATE ${HEADERS})
target_include_directories(${BENCH_TARGET_NAME} PRIVATE ${INCLUDE_DIR})
target_compile_options(${BENCH_TARGET_NAME} PRIVATE ${COMPILE_OPTIONS})
target_link_libraries(${BENCH_TARGET_NAME} PRIVATE ${BENCH_LIBRARIES})
