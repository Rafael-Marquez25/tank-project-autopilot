cmake_minimum_required(VERSION 3.16)
project(tank_control LANGUAGES C CXX)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rosidl_default_generators REQUIRED)
find_package(tank_logger REQUIRED)

# AUTO preserves simulation builds on machines without the development package.
# ON requires real GPIO support; OFF deliberately builds without lgpio.
set(TANK_CONTROL_GPIO "AUTO" CACHE STRING "GPIO backend: AUTO, ON or OFF")
set_property(CACHE TANK_CONTROL_GPIO PROPERTY STRINGS AUTO ON OFF)
if(NOT TANK_CONTROL_GPIO MATCHES "^(AUTO|ON|OFF)$")
  message(FATAL_ERROR "TANK_CONTROL_GPIO must be AUTO, ON or OFF")
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
if(TANK_CONTROL_GPIO STREQUAL "ON")
  find_package(LGPIO REQUIRED)
elseif(TANK_CONTROL_GPIO STREQUAL "AUTO")
  find_package(LGPIO QUIET)
endif()

rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/TankCommand.msg"
)
rosidl_get_typesupport_target(cpp_typesupport_target
  ${PROJECT_NAME} rosidl_typesupport_cpp
)

add_executable(tank_controller_node
  src/tank_controller_node.cpp
  src/tank_controller.cpp
)
target_compile_features(tank_controller_node PRIVATE cxx_std_17)
set_target_properties(tank_controller_node PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(tank_controller_node PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_link_libraries(tank_controller_node PRIVATE
  rclcpp::rclcpp
  tank_logger::tank_logger
  "${cpp_typesupport_target}"
)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(tank_controller_node PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(NOT TANK_CONTROL_GPIO STREQUAL "OFF" AND LGPIO_FOUND)
  target_compile_definitions(tank_controller_node PRIVATE HAS_LGPIO=1)
  target_link_libraries(tank_controller_node PRIVATE lgpio::lgpio)
  message(STATUS "tank_control: lgpio hardware support enabled")
else()
  message(WARNING "tank_control: simulation only; GPIO output is disabled")
endif()

install(TARGETS tank_controller_node
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)
install(DIRECTORY config launch
  DESTINATION share/${PROJECT_NAME}
)

ament_export_dependencies(rosidl_default_runtime)
ament_package()
