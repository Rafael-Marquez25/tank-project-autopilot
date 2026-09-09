#include "tank_control/tank_controller.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <sstream>
#include <stdexcept>

#ifdef HAS_PIGPIOD_IF2
#include <pigpiod_if2.h>
#ifdef HAS_LGPIO
#include <lgpio.h>
#endif

#include "tank_logger/timestamp_logger.hpp"

TankController::TankController(const std::string &node_name)
: Node(node_name) {
  try {
    left_enable_pin_ = declare_parameter<int>("left_enable_pin");
  } catch (const std::exception&) {
    throw std::runtime_error("Missing required parameter: left_enable_pin");
  }
  try {
    left_in1_pin_ = declare_parameter<int>("left_in1_pin");
  } catch (const std::exception&) {
    throw std::runtime_error("Missing required parameter: left_in1_pin");
  }
  try {
    left_in2_pin_ = declare_parameter<int>("left_in2_pin");
  } catch (const std::exception&) {
    throw std::runtime_error("Missing required parameter: left_in2_pin");
  }

  try {
    right_enable_pin_ = declare_parameter<int>("right_enable_pin");
  } catch (const std::exception&) {
    throw std::runtime_error("Missing required parameter: right_enable_pin");
  }
  try {
    right_in1_pin_ = declare_parameter<int>("right_in1_pin");
  } catch (const std::exception&) {
    throw std::runtime_error("Missing required parameter: right_in1_pin");
  }
  try {
    right_in2_pin_ = declare_parameter<int>("right_in2_pin");
  } catch (const std::exception&) {
    throw std::runtime_error("Missing required parameter: right_in2_pin");
  }

  try {
    max_pwm_ = declare_parameter<int>("max_pwm");
  } catch (const std::exception&) {
    throw std::runtime_error("Missing required parameter: max_pwm");
  }
  try {
    topic_name_ = declare_parameter<std::string>("command_topic");
  } catch (const std::exception&) {
    throw std::runtime_error("Missing required parameter: command_topic");
  }

#ifdef HAS_PIGPIOD_IF2
  pigpio_handle_ = pigpio_start(nullptr, nullptr);
  if (pigpio_handle_ < 0) {
    throw std::runtime_error("pigpiod connection failed. Start daemon with: sudo pigpiod");
  gpio_chip_ = declare_parameter<int>("gpio_chip", 0);
  pwm_frequency_hz_ = declare_parameter<int>("pwm_frequency_hz", 1000);

#ifdef HAS_LGPIO
  lgpio_handle_ = lgGpiochipOpen(gpio_chip_);
  if (lgpio_handle_ < 0) {
    throw std::runtime_error("lgpio connection failed for gpiochip " + std::to_string(gpio_chip_) +
                             ". Check permissions on /dev/gpiochip* (e.g. sudo usermod -a -G gpio $USER).");
  }

  set_mode(pigpio_handle_, left_enable_pin_, PI_OUTPUT);
  set_mode(pigpio_handle_, left_in1_pin_, PI_OUTPUT);
  set_mode(pigpio_handle_, left_in2_pin_, PI_OUTPUT);
  // Claim motor direction pins as outputs
  if (lgGpioClaimOutput(lgpio_handle_, 0, left_in1_pin_, 0) < 0 ||
      lgGpioClaimOutput(lgpio_handle_, 0, left_in2_pin_, 0) < 0 ||
      lgGpioClaimOutput(lgpio_handle_, 0, right_in1_pin_, 0) < 0 ||
      lgGpioClaimOutput(lgpio_handle_, 0, right_in2_pin_, 0) < 0) {
    throw std::runtime_error("Failed to claim motor direction GPIO pins as outputs with lgpio.");
  }

  set_mode(pigpio_handle_, right_enable_pin_, PI_OUTPUT);
  set_mode(pigpio_handle_, right_in1_pin_, PI_OUTPUT);
  set_mode(pigpio_handle_, right_in2_pin_, PI_OUTPUT);
  // Claim motor enable pins as outputs (for PWM speed control)
  if (lgGpioClaimOutput(lgpio_handle_, 0, left_enable_pin_, 0) < 0 ||
      lgGpioClaimOutput(lgpio_handle_, 0, right_enable_pin_, 0) < 0) {
    throw std::runtime_error("Failed to claim motor enable PWM pins as outputs with lgpio.");
  }

  set_PWM_range(pigpio_handle_, left_enable_pin_, max_pwm_);
  set_PWM_range(pigpio_handle_, right_enable_pin_, max_pwm_);

  stop_all_motors();
#else
  tank_logger::TimestampLogger::warn(
    "TankController::TankController",
    "Built without pigpiod_if2. Running in simulation mode; GPIO output is disabled.");
    "Built without lgpio. Running in simulation mode; GPIO output is disabled.");
#endif

  subscription_ = create_subscription<tank_control::msg::TankCommand>(topic_name_, 10, std::bind(&TankController::command_callback, this, std::placeholders::_1));

  tank_logger::TimestampLogger::info("TankController::TankController", std::string("Tank controller ready. Listening on topic: ") + topic_name_);
}

TankController::~TankController() {
  stop_all_motors();
#ifdef HAS_PIGPIOD_IF2
  if (pigpio_handle_ >= 0) {
    pigpio_stop(pigpio_handle_);
    pigpio_handle_ = -1;
#ifdef HAS_LGPIO
  if (lgpio_handle_ >= 0) {
    lgGpiochipClose(lgpio_handle_);
    lgpio_handle_ = -1;
  }
#endif
}

float TankController::clampf(float value, float min_value, float max_value) {
  return std::max(min_value, std::min(value, max_value));
}

void TankController::set_motor(int enable_pin, int in1_pin, int in2_pin, float normalized_speed) {
  const float v = clampf(normalized_speed, MIN_NORM_VALUE, MAX_NORM_VALUE);
  const int duty = static_cast<int>(std::round(std::abs(v) * static_cast<float>(max_pwm_)));
  const float duty_cycle_percent = std::abs(v) * 100.0f;

#ifdef HAS_PIGPIOD_IF2
  if (v >= 0.0f) {
    gpio_write(pigpio_handle_, in1_pin, 1);
    gpio_write(pigpio_handle_, in2_pin, 0);
  } else {
    gpio_write(pigpio_handle_, in1_pin, 0);
    gpio_write(pigpio_handle_, in2_pin, 1);
#ifdef HAS_LGPIO
  if (lgpio_handle_ >= 0) {
    if (v >= 0.0f) {
      lgGpioWrite(lgpio_handle_, in1_pin, 1);
      lgGpioWrite(lgpio_handle_, in2_pin, 0);
    } else {
      lgGpioWrite(lgpio_handle_, in1_pin, 0);
      lgGpioWrite(lgpio_handle_, in2_pin, 1);
    }

    // lgTxPwm(handle, gpio, pwmFrequency, pwmDutyCycle, pwmOffset, pwmCycles)
    // pwmCycles = 0 produces continuous PWM until stopped
    lgTxPwm(lgpio_handle_, enable_pin, static_cast<float>(pwm_frequency_hz_), duty_cycle_percent, 0, 0);
  }

  set_PWM_dutycycle(pigpio_handle_, enable_pin, duty);
#else
  (void)enable_pin;
  (void)in1_pin;
  (void)in2_pin;
  (void)duty;
  (void)duty_cycle_percent;
#endif
}

void TankController::stop_all_motors() {
#ifdef HAS_PIGPIOD_IF2
  if (pigpio_handle_ < 0) {
#ifdef HAS_LGPIO
  if (lgpio_handle_ < 0) {
    return;
  }

  gpio_write(pigpio_handle_, left_in1_pin_, 0);
  gpio_write(pigpio_handle_, left_in2_pin_, 0);
  gpio_write(pigpio_handle_, right_in1_pin_, 0);
  gpio_write(pigpio_handle_, right_in2_pin_, 0);
  set_PWM_dutycycle(pigpio_handle_, left_enable_pin_, 0);
  set_PWM_dutycycle(pigpio_handle_, right_enable_pin_, 0);
  lgGpioWrite(lgpio_handle_, left_in1_pin_, 0);
  lgGpioWrite(lgpio_handle_, left_in2_pin_, 0);
  lgGpioWrite(lgpio_handle_, right_in1_pin_, 0);
  lgGpioWrite(lgpio_handle_, right_in2_pin_, 0);

  // Stop PWM by setting frequency and duty to 0
  lgTxPwm(lgpio_handle_, left_enable_pin_, 0.0f, 0.0f, 0, 0);
  lgTxPwm(lgpio_handle_, right_enable_pin_, 0.0f, 0.0f, 0, 0);
#endif
}

void TankController::command_callback(const tank_control::msg::TankCommand::SharedPtr msg) {
  const float speed = clampf(msg->speed, MIN_NORM_VALUE, MAX_NORM_VALUE);
  const float turn = clampf(msg->turn, MIN_NORM_VALUE, MAX_NORM_VALUE);

  const float left = clampf(speed + turn, MIN_NORM_VALUE, MAX_NORM_VALUE);
  const float right = clampf(speed - turn, MIN_NORM_VALUE, MAX_NORM_VALUE);

  set_motor(left_enable_pin_, left_in1_pin_, left_in2_pin_, left);
  set_motor(right_enable_pin_, right_in1_pin_, right_in2_pin_, right);

  std::ostringstream oss;
  oss.setf(std::ios::fixed);
  oss.precision(2);
  oss << "cmd speed=" << speed
      << " turn=" << turn
      << " -> left=" << left
      << " right=" << right;
  tank_logger::TimestampLogger::debug("TankController::command_callback", oss.str());
}
