#include <rclcpp/rclcpp.hpp>
#include "tank_main/tank_orchestrator.hpp"

int main(int argc, char **argv) {
  rclcpp::init(argc, argv);

  auto orchestrator = std::make_shared<TankOrchestrator>("tank_orchestrator");

  // Run the node
  rclcpp::spin(orchestrator);

  rclcpp::shutdown();
  return 0;
}
