#include <rclcpp/rclcpp.hpp>
#include "tank_rc_receiver/rc_receiver.hpp"

int main(int argc, char **argv) {
  rclcpp::init(argc, argv);

  auto receiver = std::make_shared<RCReceiver>("tank_rc_receiver_node");

  rclcpp::spin(receiver);

  rclcpp::shutdown();
  return 0;
}
