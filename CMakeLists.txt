cmake_minimum_required(VERSION 3.20)
project(lob_hft CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(LOB_ENABLE_TESTS "Build unit tests" ON)

add_library(lob_hft_headers INTERFACE)
target_include_directories(lob_hft_headers INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(lob_bench src/main.cpp)
target_link_libraries(lob_bench PRIVATE lob_hft_headers)

if(MSVC)
  target_compile_options(lob_bench PRIVATE /W4 /permissive-)
  target_compile_definitions(lob_bench PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
  target_compile_options(lob_bench PRIVATE -Wall -Wextra -Wpedantic)
endif()


if(LOB_ENABLE_TESTS)
  enable_testing()
  add_executable(lob_tests tests/test_orderbook.cpp)
  target_link_libraries(lob_tests PRIVATE lob_hft_headers)
  if(MSVC)
    target_compile_options(lob_tests PRIVATE /W4 /permissive-)
  else()
    target_compile_options(lob_tests PRIVATE -Wall -Wextra -Wpedantic)
  endif()
  add_test(NAME lob_tests COMMAND lob_tests)
endif()
