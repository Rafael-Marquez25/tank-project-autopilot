#include "tank_main/tank_orchestrator.hpp"
#include "tank_logger/timestamp_logger.hpp"
#include <chrono>

using namespace std::chrono_literals;

TankOrchestrator::TankOrchestrator(const std::string &node_name)
    : Node(node_name) {
  try {
    command_topic_ = declare_parameter<std::string>("command_topic", "/tank/cmd");
    demo_mode_enabled_ = declare_parameter<bool>("demo_mode_enabled");
    demo_phase_duration_seconds_ = declare_parameter<int>("demo_phase_duration_seconds");
  } catch (const std::exception &e) {
    tank_logger::TimestampLogger::error(
        "TankOrchestrator::TankOrchestrator",
        std::string("Failed to declare parameters: ") + e.what());
    throw;
  }

  // Create publisher for tank commands
  command_publisher_ = create_publisher<tank_control::msg::TankCommand>(
      command_topic_, 10);

  tank_logger::TimestampLogger::info(
      "TankOrchestrator::TankOrchestrator",
      std::string("Tank orchestrator ready. Publishing to: ") + command_topic_);

  // If in demo mode, create a timer to execute the demo sequence
  if (demo_mode_enabled_) {
    tank_logger::TimestampLogger::info(
        "TankOrchestrator::TankOrchestrator",
        std::string("Demo mode enabled. Demo phase duration: ") + 
        std::to_string(demo_phase_duration_seconds_) + " seconds");
    
    auto demo_duration = std::chrono::seconds(demo_phase_duration_seconds_);
    demo_sequence_timer_ = create_wall_timer(
        demo_duration, 
        std::bind(&TankOrchestrator::execute_demo_sequence, this));
  }
}

void TankOrchestrator::send_command(float speed, float turn) {
  auto msg = tank_control::msg::TankCommand();
  msg.speed = speed;
  msg.turn = turn;
  command_publisher_->publish(msg);

  tank_logger::TimestampLogger::info(
      "TankOrchestrator::send_command",
      std::string("Speed: ") + std::to_string(speed) + ", Turn: " + std::to_string(turn));
}

void TankOrchestrator::stop() {
  send_command(0.0f, 0.0f);
  tank_logger::TimestampLogger::info(
      "TankOrchestrator::stop",
      "Tank stopped");
}

void TankOrchestrator::execute_demo_sequence() {
  static int demo_phase_counter = 0;
  
  // Demo sequence: move forward, turn right, turn left, stop, then repeat
  switch (demo_phase_counter % 4) {
    case 0:
      tank_logger::TimestampLogger::info(
          "TankOrchestrator::execute_demo_sequence", 
          "Demo phase 0: Moving forward");
      send_command(1.0f, 0.0f);
      break;
    case 1:
      tank_logger::TimestampLogger::info(
          "TankOrchestrator::execute_demo_sequence", 
          "Demo phase 1: Turning right");
      send_command(0.5f, 1.0f);
      break;
    case 2:
      tank_logger::TimestampLogger::info(
          "TankOrchestrator::execute_demo_sequence", 
          "Demo phase 2: Turning left");
      send_command(0.5f, -1.0f);
      break;
    case 3:
      tank_logger::TimestampLogger::info(
          "TankOrchestrator::execute_demo_sequence", 
          "Demo phase 3: Stopping");
      stop();
      break;
  }
  demo_phase_counter++;
}
