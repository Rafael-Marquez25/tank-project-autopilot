#include "tank_rc_receiver/rc_receiver.hpp"
#include "tank_logger/timestamp_logger.hpp"

#include <asm/termbits.h>
#include <sys/ioctl.h>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>

RCReceiver::RCReceiver(const std::string &node_name)
    : Node(node_name) {
  try {
    serial_port_ = declare_parameter<std::string>("serial_port");
    baud_rate_ = declare_parameter<int>("baud_rate");
    command_topic_ = declare_parameter<std::string>("command_topic");
    throttle_channel_ = declare_parameter<int>("throttle_channel");
    roll_channel_ = declare_parameter<int>("roll_channel");
  } catch (const std::exception &e) {
    tank_logger::TimestampLogger::error(
        "RCReceiver::RCReceiver",
        std::string("Failed to declare parameters: ") + e.what());
    throw;
  }

  // Create publisher
  command_publisher_ = create_publisher<tank_control::msg::TankCommand>(
      command_topic_, 10);

  tank_logger::TimestampLogger::info(
      "RCReceiver::RCReceiver",
      std::string("RC Receiver initialized. Serial port: ") + serial_port_ +
      std::string(" Baud rate: ") + std::to_string(baud_rate_));

  // Open serial port
  if (!open_serial_port()) {
    throw std::runtime_error("Failed to open serial port: " + serial_port_);
  }

  // Start serial read thread
  running_ = true;
  serial_thread_ = std::thread(&RCReceiver::serial_read_loop, this);
}

RCReceiver::~RCReceiver() {
  running_ = false;
  if (serial_thread_.joinable()) {
    serial_thread_.join();
  }
  if (serial_fd_ >= 0) {
    close(serial_fd_);
  }
}

bool RCReceiver::open_serial_port() {
  serial_fd_ = open(serial_port_.c_str(), O_RDONLY | O_NOCTTY | O_NONBLOCK);

  if (serial_fd_ < 0) {
    const int err = errno;

    tank_logger::TimestampLogger::error(
        "RCReceiver::open_serial_port",
        std::string("open() failed for ") + serial_port_ +
        " errno=" + std::to_string(err) +
        " (" + std::strerror(err) + ")");

    return false;
  }

  struct termios2 tty;
  std::memset(&tty, 0, sizeof(tty));

  // Obtener configuración actual
  if (ioctl(serial_fd_, TCGETS2, &tty) != 0) {
    const int err = errno;

    tank_logger::TimestampLogger::error(
        "RCReceiver::open_serial_port",
        std::string("TCGETS2 failed: errno=") +
        std::to_string(err) +
        " (" + std::strerror(err) + ")");

    close(serial_fd_);
    serial_fd_ = -1;
    return false;
  }

  // ============================
  // Configuración RAW
  // ============================

  tty.c_iflag = 0;
  tty.c_oflag = 0;
  tty.c_lflag = 0;

  // 8N1
  tty.c_cflag &= ~CSIZE;
  tty.c_cflag |= CS8;

  tty.c_cflag &= ~PARENB;  
  tty.c_cflag &= ~CSTOPB;   
  tty.c_cflag &= ~CRTSCTS; 

  tty.c_cflag |= CREAD;    
  tty.c_cflag |= CLOCAL;    

  // ============================
  // Baudrate EXACTO: 420000
  // ============================

  tty.c_cflag &= ~CBAUD;
  tty.c_cflag |= BOTHER;

  tty.c_ispeed = 420000;
  tty.c_ospeed = 420000;

  // Lectura no bloqueante
  tty.c_cc[VMIN] = 0;
  tty.c_cc[VTIME] = 0;

  // Aplicar configuración
  if (ioctl(serial_fd_, TCSETS2, &tty) != 0) {
    const int err = errno;

    tank_logger::TimestampLogger::error(
        "RCReceiver::open_serial_port",
        std::string("TCSETS2 failed: errno=") +
        std::to_string(err) +
        " (" + std::strerror(err) + ")");

    close(serial_fd_);
    serial_fd_ = -1;
    return false;
  }

  // Leer configuración para verificarla
  struct termios2 verify;
  std::memset(&verify, 0, sizeof(verify));

  if (ioctl(serial_fd_, TCGETS2, &verify) == 0) {
    tank_logger::TimestampLogger::info(
        "RCReceiver::open_serial_port",
        "UART configured successfully at " +
        std::to_string(verify.c_ospeed) +
        " baud");
  }

  tank_logger::TimestampLogger::info(
      "RCReceiver::open_serial_port",
      std::string("Serial port opened: ") + serial_port_);

  return true;
}

void RCReceiver::serial_read_loop() {
  uint8_t buffer[256];
  
  while (running_) {
    ssize_t bytes_read = read(serial_fd_, buffer, sizeof(buffer));
    
    if (bytes_read > 0) {
      for (ssize_t i = 0; i < bytes_read; ++i) {
        CrossfireParser::ChannelData channels = crossfire_parser_.process_byte(buffer[i]);
        
        if (channels.is_valid) {
          auto command = channels_to_command(channels);
          command_publisher_->publish(command);
          
          tank_logger::TimestampLogger::info(
              "RCReceiver::serial_read_loop",
              std::string("Speed: ") + std::to_string(command.speed) +
              std::string(" Turn: ") + std::to_string(command.turn));
        }
      }
    } else if (bytes_read < 0) {
      // Read error or no data available
      usleep(10000);  // Sleep 10ms to avoid busy-waiting
    }
  }
}

tank_control::msg::TankCommand RCReceiver::channels_to_command(
    const CrossfireParser::ChannelData &channels) {
  tank_control::msg::TankCommand cmd;
  int i = 1;
  for (const auto &e : channels.channels) {
    tank_logger::TimestampLogger::debug(
        "RCReceiver::channels_to_command",
        std::string("Channel ")+ std::to_string(i) +std::string(" value: ")+ std::to_string(e));
    i++;
  }

  // Get channel values and normalize to [-1.0, 1.0]
  float throttle = normalize_channel(channels.channels[throttle_channel_]);
  float roll = normalize_channel(channels.channels[roll_channel_]);
  
  // Map to tank command
  // Throttle → Speed
  cmd.speed = throttle;
  
  // Roll → Turn
  cmd.turn = roll;
  
  return cmd;
}

float RCReceiver::normalize_channel(uint16_t value) {
  // Crossfire channel range: 172 to 1811 (center ~992)
  // Normalize to [-1.0, 1.0]
  
  constexpr float CENTER = 992.0f;
  constexpr float RANGE = 820.0f;  // (1811 - 172) / 2
  
  float normalized = (value - CENTER) / RANGE;
  
  // Clamp to [-1.0, 1.0]
  return std::max(-1.0f, std::min(1.0f, normalized));
}
