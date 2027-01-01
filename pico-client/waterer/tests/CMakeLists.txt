cmake_minimum_required(VERSION 3.13)

project(waterer_tests LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

find_package(GTest REQUIRED)
include(GoogleTest)

add_library(disp_task_under_test OBJECT
  ../disp_task.c
)
target_include_directories(disp_task_under_test PRIVATE
  ../hal/include
  ../../common
  ../../common/hal/include
)

add_executable(disp_task_test
  $<TARGET_OBJECTS:disp_task_under_test>
  disp_task_test.cc
)

add_executable(hal_qled_test
  ../hal/src/hal_qled.c
  hal_qled_test.cc
)
target_compile_definitions(hal_qled_test PRIVATE USE_SSD1306=1)
target_include_directories(hal_qled_test PRIVATE
  include
  ..
  ../hal/include
)

foreach(test_target IN ITEMS disp_task_under_test disp_task_test hal_qled_test)
  target_compile_options(${test_target} PRIVATE
    -Wall
    -Wextra
    -Werror
    -Wno-deprecated-declarations
    -fsanitize=address,undefined
    -fno-omit-frame-pointer
  )
endforeach()

foreach(test_target IN ITEMS disp_task_test hal_qled_test)
  target_link_options(${test_target} PRIVATE -fsanitize=address,undefined)
  target_link_libraries(${test_target} PRIVATE GTest::gtest_main)
endforeach()

target_compile_options(hal_qled_test PRIVATE -Wno-unused-function)

enable_testing()
gtest_discover_tests(disp_task_test)
gtest_discover_tests(hal_qled_test)
