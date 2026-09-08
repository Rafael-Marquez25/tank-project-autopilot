#ifndef TANK_MAIN__TANK_ORCHESTRATOR_HPP_
#define TANK_MAIN__TANK_ORCHESTRATOR_HPP_

#include <memory>
#include <rclcpp/rclcpp.hpp>
#include "tank_control/msg/tank_command.hpp"

/**
 * @brief Main orchestrator node that sends commands to tank control system.
 * 
 * This node manages the overall behavior of the tank system, sending
 * commands to the TankController via ROS messages.
 */
class TankOrchestrator : public rclcpp::Node {
public:
  /**
   * @brief Construct the tank orchestrator node.
   * @param node_name Name of the ROS 2 node.
   */
  explicit TankOrchestrator(const std::string &node_name);

  /**
   * @brief Send a command to the tank controller.
   * @param speed Normalized speed [-1.0, 1.0].
   * @param turn Normalized turn [-1.0, 1.0].
   */
  void send_command(float speed, float turn);

  /**
   * @brief Stop the tank.
   */
  void stop();

private:
  /**
   * @brief Timer callback that executes the demo movement sequence.
   * Cycles through: forward, turn right, turn left, stop.
   */
  void execute_demo_sequence();

  // Publisher for tank commands
  rclcpp::Publisher<tank_control::msg::TankCommand>::SharedPtr command_publisher_;

  // Timer for autonomous demo sequence execution
  rclcpp::TimerBase::SharedPtr demo_sequence_timer_;

  // Command topic name
  std::string command_topic_;

  // Flag indicating if demo mode is enabled
  bool demo_mode_enabled_;

  // Duration (in seconds) for each phase of the demo sequence
  int demo_phase_duration_seconds_;
};

#endif  // TANK_MAIN__TANK_ORCHESTRATOR_HPP_
