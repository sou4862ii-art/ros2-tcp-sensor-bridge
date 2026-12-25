cmake_minimum_required(VERSION 3.10)
project(sensor_filter)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_msgs REQUIRED)

# ROS に依存しない計算部分（単体テストでも使う）
add_library(moving_average STATIC src/moving_average.cpp)
target_include_directories(moving_average PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_compile_features(moving_average PUBLIC cxx_std_17)

add_executable(moving_average_node src/moving_average_node.cpp)
target_link_libraries(moving_average_node moving_average)
ament_target_dependencies(moving_average_node rclcpp sensor_msgs std_msgs)

install(TARGETS moving_average_node DESTINATION lib/${PROJECT_NAME})

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  ament_add_gtest(test_moving_average test/test_moving_average.cpp)
  target_link_libraries(test_moving_average moving_average)
endif()

ament_package()
