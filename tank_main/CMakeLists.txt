cmake_minimum_required(VERSION 3.16)
project(tank_main LANGUAGES CXX)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(tank_control REQUIRED)
find_package(tank_logger REQUIRED)

add_executable(tank_main_node
  src/tank_main_node.cpp
  src/tank_orchestrator.cpp
)
target_compile_features(tank_main_node PRIVATE cxx_std_17)
set_target_properties(tank_main_node PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(tank_main_node PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_link_libraries(tank_main_node PRIVATE
  rclcpp::rclcpp
  tank_control::tank_control__rosidl_typesupport_cpp
  tank_logger::tank_logger
)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(tank_main_node PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS tank_main_node
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)
install(DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}
)

ament_package()
