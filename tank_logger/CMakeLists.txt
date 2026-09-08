cmake_minimum_required(VERSION 3.10)
project(tank_logger)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)

add_library(tank_logger src/timestamp_logger.cpp)
target_compile_features(tank_logger PUBLIC cxx_std_17)
target_include_directories(tank_logger
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

install(TARGETS tank_logger
  EXPORT export_tank_logger
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

install(DIRECTORY include/
  DESTINATION include
)

ament_export_targets(export_tank_logger HAS_LIBRARY_TARGET)
ament_export_libraries(tank_logger)
ament_export_include_directories(include)
ament_package()
