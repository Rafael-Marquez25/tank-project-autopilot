#include "tank_logger/timestamp_logger.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>

namespace {
std::mutex g_log_mutex;
}

namespace tank_logger {

std::string TimestampLogger::now() {
  using std::chrono::system_clock;

  const auto now = system_clock::now();
  const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
  const std::time_t t = system_clock::to_time_t(now);

  std::tm tm_snapshot {};
#if defined(_WIN32)
  localtime_s(&tm_snapshot, &t);
#else
  localtime_r(&t, &tm_snapshot);
#endif

  std::ostringstream oss;
  oss << std::put_time(&tm_snapshot, "%Y-%m-%d %H:%M:%S")
      << '.' << std::setfill('0') << std::setw(3) << ms.count();
  return oss.str();
}

void TimestampLogger::debug(const std::string &tag, const std::string &message) {
  print("DEBUG", tag, message);
}

void TimestampLogger::info(const std::string &tag, const std::string &message) {
  print("INFO", tag, message);
}

void TimestampLogger::warn(const std::string &tag, const std::string &message) {
  print("WARN", tag, message);
}

void TimestampLogger::error(const std::string &tag, const std::string &message) {
  print("ERROR", tag, message);
}

void TimestampLogger::print(const std::string &level, const std::string &tag, const std::string &message) {
  std::lock_guard<std::mutex> lock(g_log_mutex);
  std::cout << '[' << now() << "] [" << level << "] [" << tag << "] " << message << std::endl;
}

}  // namespace tank_logger
