#ifndef TANK_CONTROL__TANK_CONTROLLER_HPP_
#define TANK_CONTROL__TANK_CONTROLLER_HPP_

#include <string>

#include <rclcpp/rclcpp.hpp>

#include "tank_control/msg/tank_command.hpp"

/**
 * @brief ROS 2 node that converts speed/turn commands into tank motor outputs.
 */
class TankController : public rclcpp::Node {
public:
  /**
   * @brief Construct the tank controller node and initialize parameters/subscriptions.
   * @param node_name Name of the ROS 2 node.
   * @return None.
   */
  explicit TankController(const std::string &node_name);

  /**
   * @brief Safely stop motors and release GPIO resources.
   * @param None.
   * @return None.
   */
  ~TankController() override;

private:
  /**
   * @brief Clamp a float value to a closed interval.
   * @param value Input value to clamp.
   * @param min_value Lower bound.
   * @param max_value Upper bound.
   * @return Clamped value in [min_value, max_value].
   */
  static float clampf(float value, float min_value, float max_value);

  /**
   * @brief Apply a normalized speed command to one motor channel.
   * @param enable_pin PWM pin used as motor enable.
   * @param in1_pin Direction input pin 1.
   * @param in2_pin Direction input pin 2.
   * @param normalized_speed Target motor speed in [-1.0, 1.0].
   * @return None.
   */
  void set_motor(int enable_pin, int in1_pin, int in2_pin, float normalized_speed);

  /**
   * @brief Stop both motors by setting PWM to zero and disabling direction pins.
   * @param None.
   * @return None.
   */
  void stop_all_motors();

  /**
   * @brief Process a tank command and generate left/right motor commands.
   * @param msg Incoming speed/turn command message.
   * @return None.
   */
  void command_callback(const tank_control::msg::TankCommand::SharedPtr msg);

  // Minimum allowed normalized speed/turn value.
  static constexpr float MIN_NORM_VALUE = -1.0f;
  // Maximum allowed normalized speed/turn value.
  static constexpr float MAX_NORM_VALUE = 1.0f;

  // Subscription used to receive tank movement commands.
  rclcpp::Subscription<tank_control::msg::TankCommand>::SharedPtr subscription_;

  // ROS topic name where tank commands are received.
  std::string topic_name_;

  // Left motor PWM enable pin (BCM numbering).
  int left_enable_pin_{};
  // Left motor direction input pin 1 (BCM numbering).
  int left_in1_pin_{};
  // Left motor direction input pin 2 (BCM numbering).
  int left_in2_pin_{};

  // Right motor PWM enable pin (BCM numbering).
  int right_enable_pin_{};
  // Right motor direction input pin 1 (BCM numbering).
  int right_in1_pin_{};
  // Right motor direction input pin 2 (BCM numbering).
  int right_in2_pin_{};

  // Maximum PWM duty value used to scale normalized speed.
  int max_pwm_{};
  // GPIO chip device number (e.g. 0 for Raspberry Pi 4, 4 for Raspberry Pi 5).
  int gpio_chip_{0};

  // Handle used by pigpiod_if2 client connection; -1 means disconnected.
  int pigpio_handle_{-1};
  // PWM frequency in Hz for motor speed control.
  int pwm_frequency_hz_{1000};

  // Maximum PWM duty value used to scale normalized speed (0-100% duty cycle).
  int max_pwm_{255};

  // Handle returned by lgGpiochipOpen(); -1 means disconnected.
  int lgpio_handle_{-1};
};

#endif  // TANK_CONTROL__TANK_CONTROLLER_HPP_
