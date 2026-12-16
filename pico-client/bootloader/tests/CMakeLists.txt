cmake_minimum_required(VERSION 3.13)

project(bootloader_tests LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

find_package(GTest REQUIRED)
include(GoogleTest)

add_executable(running_slot_test
  running_slot_test.c
  running_slot_gtest.cc
)

target_include_directories(running_slot_test PRIVATE
  ..
  ../../common/hal/include
  ../../../common
)

target_compile_options(running_slot_test PRIVATE
  -Wall
  -Wextra
  -Werror
  -fno-builtin
  -fsanitize=address,undefined
  -fno-omit-frame-pointer
)
target_link_options(running_slot_test PRIVATE -fsanitize=address,undefined)
target_link_libraries(running_slot_test PRIVATE GTest::gtest_main)

enable_testing()
gtest_discover_tests(running_slot_test)
