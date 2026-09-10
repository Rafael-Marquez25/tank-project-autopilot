#include "tank_gpio/tank_controller.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <sstream>
#include <stdexcept>

#ifdef HAS_LGPIO
#include <lgpio.h>
#endif

#include "tank_logger/timestamp_logger.hpp"

#ifdef HAS_LGPIO
int TankController::stop_pwm(int pin) {
  // Some lgpio versions reject zero-frequency PWM when no transmission is active.
  const int busy = lgTxBusy(lgpio_handle_, pin, LG_TX_PWM);
  if (busy > 0) {
    return lgTxPwm(lgpio_handle_, pin, 0.0f, 0.0f, 0, 0);
  }
  return busy;
}

void TankController::check_gpio(int result, const std::string &operation) {
  // lgTxPwm returns remaining queue slots on success, not necessarily zero.
  if (result < 0) {
    throw std::runtime_error(
      operation + ": " + lguErrorText(result) + " (" + std::to_string(result) + ")");
  }
}

void TankController::report_cleanup_error(
  int result, const char *operation, int resource) noexcept {
  if (result < 0) {
    std::fprintf(stderr, "[TankController] %s (%d): %s (%d)\n",
      operation, resource, lguErrorText(result), result);
  }
}
#endif

TankController::TankController(const std::string &node_name)
: Node(node_name), topic_name_(declare_parameter<std::string>("command_topic")) {
  // TODO create a declere or get parameter library
  left_motor_.enable_pin = declare_parameter<int>("left_enable_pin");
  left_motor_.in1_pin = declare_parameter<int>("left_in1_pin");
  left_motor_.in2_pin = declare_parameter<int>("left_in2_pin");
  right_motor_.enable_pin = declare_parameter<int>("right_enable_pin");
  right_motor_.in1_pin = declare_parameter<int>("right_in1_pin");
  right_motor_.in2_pin = declare_parameter<int>("right_in2_pin");
  max_pwm_ = declare_parameter<int>("max_pwm", 255);
  gpio_chip_ = declare_parameter<int>("gpio_chip", 0);
  pwm_frequency_hz_ = declare_parameter<int>("pwm_frequency_hz", 1000);
  simulation_mode_ = declare_parameter<bool>("simulation_mode", false);

  // Claim both enable lines low before touching any direction line.
  claimed_pins_ = {left_motor_.enable_pin, right_motor_.enable_pin,
    left_motor_.in1_pin, left_motor_.in2_pin, right_motor_.in1_pin, right_motor_.in2_pin};
  auto sorted_pins = claimed_pins_;
  std::sort(sorted_pins.begin(), sorted_pins.end());
  if (sorted_pins.front() < 0 ||
      std::adjacent_find(sorted_pins.begin(), sorted_pins.end()) != sorted_pins.end()) {
    throw std::invalid_argument("Motor GPIO line offsets must be non-negative and distinct");
  }
  if (gpio_chip_ < 0) {
    throw std::invalid_argument("gpio_chip must be non-negative");
  }
  if (pwm_frequency_hz_ < 1 || pwm_frequency_hz_ > 10000) {
    throw std::invalid_argument("pwm_frequency_hz must be between 1 and 10000 Hz");
  }
  if (max_pwm_ <= 0) {
    throw std::invalid_argument("max_pwm must be positive");
  }
  if (topic_name_.empty()) {
    throw std::invalid_argument("command_topic must not be empty");
  }

  try {
    if (simulation_mode_) {
      tank_logger::TimestampLogger::warn(
        "TankController", "Simulation requested; GPIO output is disabled.");
    } else {
      initialize_gpio();
    }
    subscription_ = create_subscription<tank_msgs::msg::TankCommand>(
      topic_name_, 10, std::bind(&TankController::command_callback, this, std::placeholders::_1));
    tank_logger::TimestampLogger::info(
      "TankController", "Tank controller ready. Listening on topic: " + topic_name_);
  } catch (...) {
    // The destructor is not called when construction fails.
    release_gpio();
    throw;
  }
}

TankController::~TankController() {
  release_gpio();
}

void TankController::initialize_gpio() {
#ifdef HAS_LGPIO
  lgpio_handle_ = lgGpiochipOpen(gpio_chip_);
  check_gpio(lgpio_handle_, "Cannot open /dev/gpiochip" + std::to_string(gpio_chip_) +
    "; check gpio_chip and device permissions");

  lgChipInfo_t chip_info{};
  check_gpio(lgGpioGetChipInfo(lgpio_handle_, &chip_info), "Cannot read GPIO chip information");
  for (const int pin : claimed_pins_) {
    if (pin >= chip_info.lines) {
      throw std::invalid_argument("GPIO line " + std::to_string(pin) +
        " is outside /dev/gpiochip" + std::to_string(gpio_chip_));
    }
  }
  for (const int pin : claimed_pins_) {
    check_gpio(lgGpioClaimOutput(lgpio_handle_, 0, pin, 0),
      "Cannot claim GPIO " + std::to_string(pin));
    ++claimed_pin_count_;
  }
  tank_logger::TimestampLogger::info(
    "TankController", "GPIO ready on /dev/gpiochip" + std::to_string(gpio_chip_) +
    " (" + chip_info.name + "), PWM " + std::to_string(pwm_frequency_hz_) + " Hz");
#else
  simulation_mode_ = true;
  tank_logger::TimestampLogger::warn(
    "TankController", "Built without lgpio. Running in simulation mode; GPIO output is disabled.");
#endif
}

void TankController::release_gpio() noexcept {
  stop_all_motors();
#ifdef HAS_LGPIO
  if (lgpio_handle_ >= 0) {
    // Close releases all claimed lines, including a partially initialized set.
    report_cleanup_error(lgGpiochipClose(lgpio_handle_), "Close gpiochip", gpio_chip_);
    lgpio_handle_ = -1;
  }
#endif
  claimed_pin_count_ = 0;
}

void TankController::set_motor(Motor &motor, float normalized_speed) {
  const float speed = std::clamp(normalized_speed, -1.0f, 1.0f);
  const double duty = std::round(std::abs(static_cast<double>(speed)) * max_pwm_);
  int direction = 0;
  if (duty != 0.0) {
    if (speed > 0.0f) {
      direction = 1;
    } else {
      direction = -1;
    }
  }

#ifdef HAS_LGPIO
  if (!simulation_mode_) {
    if (direction != motor.direction || direction == 0) {
      // Cancel PWM and force enable low before changing the H-bridge direction.
      check_gpio(stop_pwm(motor.enable_pin),
        "Stop PWM on GPIO " + std::to_string(motor.enable_pin));
      check_gpio(lgGpioWrite(lgpio_handle_, motor.enable_pin, 0),
        "Disable motor on GPIO " + std::to_string(motor.enable_pin));
      check_gpio(lgGpioWrite(lgpio_handle_, motor.in1_pin, 0),
        "Clear direction GPIO " + std::to_string(motor.in1_pin));
      check_gpio(lgGpioWrite(lgpio_handle_, motor.in2_pin, 0),
        "Clear direction GPIO " + std::to_string(motor.in2_pin));
      if (direction != 0) {
        int active_pin = motor.in2_pin;
        if (direction > 0) {
          active_pin = motor.in1_pin;
        }
        check_gpio(lgGpioWrite(lgpio_handle_, active_pin, 1),
          "Set direction GPIO " + std::to_string(active_pin));
      }
    }
    if (direction != 0) {
      const float duty_percent = static_cast<float>(100.0 * duty / max_pwm_);
      check_gpio(lgTxPwm(lgpio_handle_, motor.enable_pin,
        static_cast<float>(pwm_frequency_hz_), duty_percent, 0, 0),
        "Set PWM on GPIO " + std::to_string(motor.enable_pin));
    }
  }
#endif
  motor.direction = direction;
}

void TankController::stop_all_motors() noexcept {
#ifdef HAS_LGPIO
  if (lgpio_handle_ >= 0) {
    for (std::size_t i = 0; i < claimed_pin_count_; ++i) {
      const int pin = claimed_pins_[i];
      if (pin == left_motor_.enable_pin || pin == right_motor_.enable_pin) {
        report_cleanup_error(stop_pwm(pin), "Stop PWM", pin);
      }
      // Cancelling PWM alone does not guarantee that the last output level is low.
      report_cleanup_error(lgGpioWrite(lgpio_handle_, pin, 0), "Clear GPIO", pin);
    }
  }
#endif
  left_motor_.direction = 0;
  right_motor_.direction = 0;
}

void TankController::command_callback(const tank_msgs::msg::TankCommand::SharedPtr msg) {
  if (!std::isfinite(msg->speed) || !std::isfinite(msg->turn)) {
    stop_all_motors();
    tank_logger::TimestampLogger::warn("TankController", "Non-finite command rejected; stopping motors.");
    return;
  }
  const float speed = std::clamp(msg->speed, -1.0f, 1.0f);
  const float turn = std::clamp(msg->turn, -1.0f, 1.0f);
  const float left = std::clamp(speed + turn, -1.0f, 1.0f);
  const float right = std::clamp(speed - turn, -1.0f, 1.0f);

  try {
    set_motor(left_motor_, left);
    set_motor(right_motor_, right);
  } catch (...) {
    // Stop both channels if either one fails, then let main report a fatal error.
    stop_all_motors();
    throw;
  }

  std::ostringstream oss;
  oss.setf(std::ios::fixed);
  oss.precision(2);
  oss << "cmd speed=" << speed << " turn=" << turn
      << " -> left=" << left << " right=" << right;
  tank_logger::TimestampLogger::debug("TankController::command_callback", oss.str());
}
