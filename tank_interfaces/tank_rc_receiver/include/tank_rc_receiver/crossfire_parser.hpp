#ifndef TANK_RC_RECEIVER__CROSSFIRE_PARSER_HPP_
#define TANK_RC_RECEIVER__CROSSFIRE_PARSER_HPP_

#include <cstdint>
#include <vector>

/**
 * @brief Parser for ELRS Crossfire protocol.
 * 
 * Crossfire uses a frame-based serial protocol:
 * - Device address (1 byte)
 * - Frame length (1 byte) - excludes address and length bytes
 * - Frame type (1 byte)
 * - Payload (variable length)
 * - CRC (1 byte)
 * 
 * Common frame types:
 * - 0x16: Channels (16 channels of 11-bit data)
 */
class CrossfireParser {
public:
  /**
   * @brief Crossfire channel data (16 channels, 11-bit resolution)
   * Range: 172 to 1811 (center ~992)
   */
  struct ChannelData {
    uint16_t channels[16];
    bool is_valid = false;
  };

  /**
   * @brief Process incoming byte and return channel data if frame is complete.
   * @param byte Input byte from serial
   * @return ChannelData if valid frame received, otherwise invalid
   */
  ChannelData process_byte(uint8_t byte);

  /**
   * @brief Reset parser state
   */
  void reset();

private:
  // Parser state machine
  enum class State {
    WAITING_ADDRESS,
    WAITING_LENGTH,
    WAITING_TYPE,
    WAITING_PAYLOAD,
    WAITING_CRC
  };

  State state_ = State::WAITING_ADDRESS;
  std::vector<uint8_t> frame_buffer_;
  uint8_t frame_length_ = 0;
  uint8_t frame_type_ = 0;

  /**
   * @brief Calculate CRC8 checksum
   */
  uint8_t crc8(const uint8_t* data, size_t length);

  /**
   * @brief Decode 11-bit channels from 22-byte payload
   * Crossfire packs 16 channels of 11-bit data into 22 bytes
   */
  ChannelData decode_channels(const std::vector<uint8_t>& payload);
};

#endif  // TANK_RC_RECEIVER__CROSSFIRE_PARSER_HPP_
