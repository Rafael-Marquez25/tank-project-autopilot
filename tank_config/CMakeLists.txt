cmake_minimum_required(VERSION 3.10)
project(tank_config)

find_package(ament_cmake REQUIRED)

# Install configuration files
install(DIRECTORY config/
  DESTINATION share/${PROJECT_NAME}/config
)

ament_package()
