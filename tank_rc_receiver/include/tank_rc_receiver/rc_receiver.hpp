#ifndef TANK_RC_RECEIVER__RC_RECEIVER_HPP_
#define TANK_RC_RECEIVER__RC_RECEIVER_HPP_

#include <string>
#include <memory>
#include <thread>
#include <atomic>

#include <rclcpp/rclcpp.hpp>
#include "tank_control/msg/tank_command.hpp"
#include "tank_rc_receiver/crossfire_parser.hpp"

/**
 * @brief ROS 2 node that reads RC commands from serial port (ELRS Crossfire).
 * 
 * Reads UART data from the Crossfire receiver and converts channel values
 * to normalized speed/turn commands for the tank.
 */
class RCReceiver : public rclcpp::Node {
public:
  /**
   * @brief Construct the RC receiver node.
   * @param node_name Name of the ROS 2 node.
   */
  explicit RCReceiver(const std::string &node_name);

  /**
   * @brief Clean up resources and close serial port.
   */
  ~RCReceiver() override;

private:
  /**
   * @brief Open and configure serial port.
   * @return true if successful
   */
  bool open_serial_port();

  /**
   * @brief Read and process data from serial port.
   * Runs in separate thread.
   */
  void serial_read_loop();

  /**
   * @brief Convert Crossfire channel values to tank commands.
   * Channel mapping:
   *   - Channel 1 (Pitch/Throttle): Speed control [-1.0, 1.0]
   *   - Channel 0 (Roll): Turn control [-1.0, 1.0]
   */
  tank_control::msg::TankCommand channels_to_command(
      const CrossfireParser::ChannelData &channels);

  /**
   * @brief Normalize channel value from Crossfire range to [-1.0, 1.0]
   * Crossfire channel range: 172 to 1811 (center ~992)
   */
  float normalize_channel(uint16_t value);

  // Serial port file descriptor
  int serial_fd_ = -1;

  // Publisher for tank commands
  rclcpp::Publisher<tank_control::msg::TankCommand>::SharedPtr command_publisher_;

  // Serial read thread
  std::thread serial_thread_;
  std::atomic<bool> running_{false};

  // Crossfire parser
  CrossfireParser crossfire_parser_;

  // Configuration
  std::string serial_port_;
  int baud_rate_ = 420800;  // ELRS Crossfire standard
  std::string command_topic_;

  // Channel mapping
  int throttle_channel_ = 1;  // Pitch - forward/backward
  int roll_channel_ = 0;      // Roll - left/right
};

#endif  // TANK_RC_RECEIVER__RC_RECEIVER_HPP_
