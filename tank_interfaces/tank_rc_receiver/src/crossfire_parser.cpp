#include "tank_rc_receiver/crossfire_parser.hpp"

// CRSF (Crossfire) protocol constants
constexpr uint8_t CRSF_ADDRESS_RECEIVER = 0xC8;
constexpr uint8_t CRSF_FRAMETYPE_CHANNELS = 0x16;

CrossfireParser::ChannelData CrossfireParser::process_byte(uint8_t byte) {
  ChannelData result;
  result.is_valid = false;

  switch (state_) {

    case State::WAITING_ADDRESS:
      if (byte == CRSF_ADDRESS_RECEIVER) {
        frame_buffer_.clear();
        frame_buffer_.push_back(byte);  // address
        state_ = State::WAITING_LENGTH;
      }
      break;

    case State::WAITING_LENGTH:
      frame_length_ = byte;
      frame_buffer_.push_back(byte);  // length

      if (frame_length_ < 2 || frame_length_ > 64) {
        reset();
      } else {
        state_ = State::WAITING_TYPE;
      }
      break;

    case State::WAITING_TYPE:
      frame_type_ = byte;
      frame_buffer_.push_back(byte);  // type
      if (frame_length_ == 2) {
        state_ = State::WAITING_CRC;
      } else {
        state_ = State::WAITING_PAYLOAD;
      }
      break;

    case State::WAITING_PAYLOAD:
      frame_buffer_.push_back(byte);
      if (frame_buffer_.size() == static_cast<size_t>(frame_length_ + 1)) {
        state_ = State::WAITING_CRC;
      }
      break;

    case State::WAITING_CRC: {

      const size_t crc_length = frame_buffer_.size() - 2;

      const uint8_t expected_crc =
          crc8(frame_buffer_.data() + 2, crc_length);

      if (expected_crc == byte) {

        if (frame_type_ == CRSF_FRAMETYPE_CHANNELS) {
          if (frame_length_ == 24 &&
              frame_buffer_.size() == 25) {

            std::vector<uint8_t> payload(
                frame_buffer_.begin() + 3,
                frame_buffer_.end());

            result = decode_channels(payload);
          }
        }
      }

      // Always wait for the next frame.
      reset();
      break;
    }
  }

  return result;
}

void CrossfireParser::reset() {
  state_ = State::WAITING_ADDRESS;
  frame_buffer_.clear();
  frame_length_ = 0;
  frame_type_ = 0;
}

uint8_t CrossfireParser::crc8(const uint8_t* data, size_t length) {
  uint8_t crc = 0;
  for (size_t i = 0; i < length; ++i) {
    crc = crc ^ data[i];
    for (int j = 0; j < 8; ++j) {
      if (crc & 0x80) {
        crc = (crc << 1) ^ 0xD5;
      } else {
        crc = crc << 1;
      }
    }
  }
  return crc;
}

CrossfireParser::ChannelData CrossfireParser::decode_channels(
    const std::vector<uint8_t>& payload) {

  ChannelData result;
  result.is_valid = false;

  if (payload.size() != 22) {
    return result;
  }

  uint32_t bit_buffer = 0;
  int bits_in_buffer = 0;
  size_t byte_index = 0;

  for (int channel = 0; channel < 16; ++channel) {

    while (bits_in_buffer < 11 && byte_index < payload.size()) {
      bit_buffer |=
          static_cast<uint32_t>(payload[byte_index++])
          << bits_in_buffer;

      bits_in_buffer += 8;
    }

    if (bits_in_buffer < 11) {
      return result;
    }

    result.channels[channel] =
        static_cast<uint16_t>(bit_buffer & 0x7FF);

    bit_buffer >>= 11;
    bits_in_buffer -= 11;
  }

  result.is_valid = true;
  return result;
}
