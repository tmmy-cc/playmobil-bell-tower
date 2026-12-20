# Host tests of the firmware logic with GoogleTest, built against stand-ins for the ESP8266 libraries.
cmake_minimum_required(VERSION 3.20)
project(bell_tower_host_tests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(GTest REQUIRED)
include(GoogleTest)
enable_testing()

set(FIRMWARE_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/../../src)

add_compile_options(-Wall -Wextra -Werror)

# Stand-ins for the ESP8266 globals, the clock and the drive, and the page rendering helper.
add_library(host_fakes STATIC fakes.cpp page.cpp ${FIRMWARE_SOURCES}/web_ui.cpp ${FIRMWARE_SOURCES}/config.cpp
                              ${FIRMWARE_SOURCES}/schedule.cpp)
target_include_directories(host_fakes PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/stubs
                                             ${FIRMWARE_SOURCES})

add_executable(schedule_test schedule_test.cpp ${FIRMWARE_SOURCES}/schedule.cpp)
target_include_directories(schedule_test PRIVATE ${FIRMWARE_SOURCES})
target_link_libraries(schedule_test PRIVATE GTest::gtest_main)

add_executable(config_test config_test.cpp)
target_link_libraries(config_test PRIVATE host_fakes GTest::gtest_main)

add_executable(web_ui_test web_ui_test.cpp)
target_link_libraries(web_ui_test PRIVATE host_fakes GTest::gmock GTest::gtest_main)

foreach(test schedule_test config_test web_ui_test)
  gtest_discover_tests(${test} DISCOVERY_MODE PRE_TEST)
endforeach()

# Renders the settings page to a file, to look at in a browser.
add_executable(render_page render_page.cpp)
target_link_libraries(render_page PRIVATE host_fakes)
install(TARGETS render_page)
