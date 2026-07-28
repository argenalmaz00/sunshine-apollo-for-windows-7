#pragma once

#include <memory>
#include <string>
#include "src/platform/common.h"

namespace platf::win_touch {
  enum class touch_input_backend_e { auto_select, synthetic_pointer, mouse, virtual_hid, disabled };

  class touch_backend_t {
  public:
    virtual ~touch_backend_t() = default;
    virtual bool available() const noexcept = 0;
    virtual bool touch_update(const touch_port_t &, const touch_input_t &) noexcept = 0;
    virtual bool pen_update(const touch_port_t &, const pen_input_t &) noexcept = 0;
    virtual void reset() noexcept = 0;
    virtual const char *name() const noexcept = 0;
  };

  touch_input_backend_e parse_touch_input_backend(const std::string &value) noexcept;
  std::unique_ptr<touch_backend_t> create_touch_backend(touch_input_backend_e requested, const std::string &hid_path);
}
