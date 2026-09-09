cmake_minimum_required(VERSION 3.10)
project(tank_control)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rosidl_default_generators REQUIRED)
find_package(tank_logger REQUIRED)

find_library(PIGPIOD_IF2_LIBRARY pigpiod_if2)
find_library(LGPIO_LIBRARY lgpio)

rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/TankCommand.msg"
)

add_executable(tank_controller_node
  src/tank_controller_node.cpp
  src/tank_controller.cpp
)
target_link_libraries(tank_controller_node
  PRIVATE
    rclcpp::rclcpp
    tank_logger::tank_logger
)

target_compile_features(tank_controller_node PUBLIC cxx_std_17)

if(COMMAND rosidl_get_typesupport_target)
  rosidl_get_typesupport_target(cpp_typesupport_target ${PROJECT_NAME} "rosidl_typesupport_cpp")
  target_link_libraries(tank_controller_node PRIVATE "${cpp_typesupport_target}")
else()
  rosidl_target_interfaces(tank_controller_node ${PROJECT_NAME} "rosidl_typesupport_cpp")
endif()

target_include_directories(tank_controller_node
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

if(PIGPIOD_IF2_LIBRARY)
  target_compile_definitions(tank_controller_node PRIVATE HAS_PIGPIOD_IF2=1)
  target_link_libraries(tank_controller_node PRIVATE ${PIGPIOD_IF2_LIBRARY})
if(LGPIO_LIBRARY)
  target_compile_definitions(tank_controller_node PRIVATE HAS_LGPIO=1)
  target_link_libraries(tank_controller_node PRIVATE ${LGPIO_LIBRARY})
else()
  message(WARNING "pigpiod_if2 library not found. Building in simulation mode (no GPIO output).")
  message(WARNING "lgpio library not found. Building in simulation mode (no GPIO output).")
endif()

install(TARGETS
  tank_controller_node
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY include/
  DESTINATION include
)

install(DIRECTORY config launch
  DESTINATION share/${PROJECT_NAME}
)

ament_export_dependencies(rosidl_default_runtime)
ament_package()
