cmake_minimum_required(VERSION 3.16)
project(tank_config LANGUAGES NONE)

find_package(ament_cmake REQUIRED)

# Install configuration files
install(DIRECTORY config/
  DESTINATION share/${PROJECT_NAME}/config
)

ament_package()
