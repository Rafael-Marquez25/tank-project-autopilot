cmake_minimum_required(VERSION 3.16)
project(tank_logger LANGUAGES CXX)

find_package(ament_cmake REQUIRED)
find_package(Threads REQUIRED)

add_library(tank_logger src/timestamp_logger.cpp)
add_library(tank_logger::tank_logger ALIAS tank_logger)
target_compile_features(tank_logger PUBLIC cxx_std_17)
set_target_properties(tank_logger PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(tank_logger PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include/${PROJECT_NAME}>
)
target_link_libraries(tank_logger PRIVATE Threads::Threads)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(tank_logger PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS tank_logger
  EXPORT export_tank_logger
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)
install(DIRECTORY include/
  DESTINATION include/${PROJECT_NAME}
)

ament_export_targets(export_tank_logger HAS_LIBRARY_TARGET)
ament_export_dependencies(Threads)
ament_package()
