cmake_minimum_required(VERSION 3.10)
project(tank_main)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(tank_control REQUIRED)
find_package(tank_logger REQUIRED)

add_executable(tank_main_node
  src/tank_main_node.cpp
  src/tank_orchestrator.cpp
)

target_link_libraries(tank_main_node
  PRIVATE
    rclcpp::rclcpp
    ${tank_control_TARGETS}
    tank_logger::tank_logger
)

target_compile_features(tank_main_node PUBLIC cxx_std_17)

target_include_directories(tank_main_node
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

install(TARGETS
  tank_main_node
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY include/
  DESTINATION include
)

install(DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}
)

ament_package()
