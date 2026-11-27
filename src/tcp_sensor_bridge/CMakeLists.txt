cmake_minimum_required(VERSION 3.10)
project(tcp_sensor_bridge)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_msgs REQUIRED)

# ROS に依存しない解析部分（単体テストでも使う）
add_library(line_parser src/line_parser.cpp)
target_include_directories(line_parser PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_compile_features(line_parser PUBLIC cxx_std_17)

add_executable(bridge_node src/bridge_node.cpp)
target_link_libraries(bridge_node line_parser)
ament_target_dependencies(bridge_node rclcpp sensor_msgs std_msgs)

install(TARGETS bridge_node DESTINATION lib/${PROJECT_NAME})
install(TARGETS line_parser ARCHIVE DESTINATION lib LIBRARY DESTINATION lib)
install(DIRECTORY include/ DESTINATION include)

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  ament_add_gtest(test_line_parser test/test_line_parser.cpp)
  target_link_libraries(test_line_parser line_parser)
endif()

ament_package()
