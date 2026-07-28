#pragma once
#include <cstdint>
namespace platf::win_touch::hid_protocol {
  inline constexpr std::uint32_t magic = 0x48545041; // APTH
  inline constexpr std::uint16_t version = 1;
  enum class kind_e: std::uint16_t { touch = 1, pen = 2, reset = 3 };
#pragma pack(push, 1)
  struct packet_t {
    std::uint32_t magic_value {magic}; std::uint16_t protocol_version {version}; kind_e kind {};
    std::uint32_t pointer_id {}; std::uint8_t event_type {}; std::uint8_t tool_type {}; std::uint8_t buttons {}; std::uint8_t reserved {};
    float x {}; float y {}; float pressure {}; float major {}; float minor {}; std::uint16_t rotation {}; std::uint8_t tilt {}; std::uint8_t reserved2 {};
  };
#pragma pack(pop)
}
