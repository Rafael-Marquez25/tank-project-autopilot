#ifndef TANK_LOGGER__TIMESTAMP_LOGGER_HPP_
#define TANK_LOGGER__TIMESTAMP_LOGGER_HPP_

#include <string>

namespace tank_logger {

/**
 * @brief Reusable logger that prints messages with millisecond timestamps.
 */
class TimestampLogger {
public:
  /**
   * @brief Get current local timestamp string.
   * @param None.
   * @return Timestamp formatted as YYYY-MM-DD HH:MM:SS.mmm.
   */
  static std::string now();

  /**
   * @brief Print a debug log line.
   * @param tag Source tag (module or node name).
   * @param message Message content.
   * @return None.
   */
  static void debug(const std::string &tag, const std::string &message);

  /**
   * @brief Print an info log line.
   * @param tag Source tag (module or node name).
   * @param message Message content.
   * @return None.
   */
  static void info(const std::string &tag, const std::string &message);

  /**
   * @brief Print a warning log line.
   * @param tag Source tag (module or node name).
   * @param message Message content.
   * @return None.
   */
  static void warn(const std::string &tag, const std::string &message);

  /**
   * @brief Print an error log line.
   * @param tag Source tag (module or node name).
   * @param message Message content.
   * @return None.
   */
  static void error(const std::string &tag, const std::string &message);

private:
  /**
   * @brief Internal print implementation used by all public log levels.
   * @param level Log severity label.
   * @param tag Source tag (module or node name).
   * @param message Message content.
   * @return None.
   */
  static void print(const std::string &level, const std::string &tag, const std::string &message);
};

}  // namespace tank_logger

#endif  // TANK_LOGGER__TIMESTAMP_LOGGER_HPP_
