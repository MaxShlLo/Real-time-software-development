cmake_minimum_required(VERSION 3.16)
project(lab4_testing)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -Wpedantic)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(std_srvs REQUIRED)

add_library(lab4_nodes src/low_pass_filter.cpp src/filter_node.cpp src/battery_monitor.cpp)
target_include_directories(lab4_nodes PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>)
ament_target_dependencies(lab4_nodes rclcpp std_msgs std_srvs)

add_executable(filter_node src/filter_main.cpp)
target_link_libraries(filter_node lab4_nodes)
add_executable(battery_monitor src/battery_main.cpp)
target_link_libraries(battery_monitor lab4_nodes)

install(TARGETS lab4_nodes filter_node battery_monitor
  ARCHIVE DESTINATION lib LIBRARY DESTINATION lib RUNTIME DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY include/ DESTINATION include)

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  find_package(ament_cmake_gmock REQUIRED)
  find_package(GTest CONFIG REQUIRED)
  find_package(rtest REQUIRED)

  ament_add_gtest(test_low_pass_filter test/test_low_pass_filter.cpp src/low_pass_filter.cpp)
  target_include_directories(test_low_pass_filter PRIVATE include)

  ament_add_gtest(test_filter_death test/test_filter_death.cpp src/low_pass_filter.cpp
    ENV GTEST_DEATH_TEST_STYLE=threadsafe)
  target_include_directories(test_filter_death PRIVATE include)

  ament_add_gtest(test_filter_node test/test_filter_node.cpp ENV ROS_DOMAIN_ID=144 TIMEOUT 30)
  target_link_libraries(test_filter_node lab4_nodes)

  # Спільна копія GMock для rtest.
  ament_find_gmock()
  set(GMOCK_LIBRARIES rtest::rtest_common)
  get_target_property(GMOCK_INCLUDE_DIRS GTest::gmock INTERFACE_INCLUDE_DIRECTORIES)
  ament_add_gmock(test_battery_monitor test/test_main.cpp test/test_battery_monitor.cpp
    src/battery_monitor.cpp SKIP_LINKING_MAIN_LIBRARIES TIMEOUT 30)
  target_include_directories(test_battery_monitor PRIVATE include test)
  ament_target_dependencies(test_battery_monitor rclcpp std_msgs std_srvs)
  target_link_libraries(test_battery_monitor
    rtest::publisher_mock rtest::subscription_mock rtest::timer_mock rtest::service_mock)
endif()

ament_package()
