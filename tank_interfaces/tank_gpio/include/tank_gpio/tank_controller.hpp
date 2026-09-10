#ifndef TANK_GPIO__TANK_CONTROLLER_HPP_
#define TANK_GPIO__TANK_CONTROLLER_HPP_

#include <array>
#include <cstddef>
#include <string>

#include <rclcpp/node.hpp>
#include <rclcpp/subscription.hpp>

#include "tank_msgs/msg/tank_command.hpp"

/// Converts speed/turn commands into motor outputs using lgpio.
class TankController : public rclcpp::Node {
public:
  explicit TankController(const std::string &node_name);
  ~TankController() override;

private:
  struct Motor {
    // Line offsets on the selected gpiochip, not physical header pin numbers.
    int enable_pin{};
    int in1_pin{};
    int in2_pin{};
    int direction{0};
  };

  void initialize_gpio();
  void release_gpio() noexcept;
  void set_motor(Motor &motor, float normalized_speed);
  // Attempts every stop operation even when one GPIO operation fails.
  void stop_all_motors() noexcept;
  void command_callback(const tank_msgs::msg::TankCommand::SharedPtr msg);

#ifdef HAS_LGPIO
  int stop_pwm(int pin);
  void check_gpio(int result, const std::string &operation);
  void report_cleanup_error(int result, const char *operation, int resource) noexcept;
#endif

  rclcpp::Subscription<tank_msgs::msg::TankCommand>::SharedPtr subscription_;
  std::string topic_name_;
  Motor left_motor_;
  Motor right_motor_;

  // Legacy PWM resolution: normalized speed is quantized, then converted to percent.
  int max_pwm_{255};
  int gpio_chip_{0};
  int pwm_frequency_hz_{1000};
  bool simulation_mode_{false};

  int lgpio_handle_{-1};
  std::array<int, 6> claimed_pins_{};
  std::size_t claimed_pin_count_{0};
};

#endif  // TANK_GPIO__TANK_CONTROLLER_HPP_
