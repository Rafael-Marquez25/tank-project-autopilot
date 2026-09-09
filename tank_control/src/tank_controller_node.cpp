#include <exception>
#include <rclcpp/rclcpp.hpp>

#include "tank_control/tank_controller.hpp"
#include "tank_logger/timestamp_logger.hpp"

int main(int argc, char **argv) {
  rclcpp::init(argc, argv);
  int exit_code = 0;
  try {
    auto node = std::make_shared<TankController>("tank_controller_node");
    rclcpp::spin(node);
  } catch (const std::exception &e) {
    exit_code = 1;
    tank_logger::TimestampLogger::error(
      "tank_controller_node",
      std::string("Fatal error: ") + e.what());
  }
  rclcpp::shutdown();
  return exit_code;
}
