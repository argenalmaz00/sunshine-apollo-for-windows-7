#pragma once
#include <Windows.h>
#include <cstdint>
#include <functional>
#include "input_touch_backend.h"

namespace platf::win_touch {
  struct virtual_desktop_t { long x, y, width, height; };
  struct mouse_touch_state_t { bool active {}; std::uint32_t pointer_id {}; bool left_button_down {}; };
  using send_input_fn_t = std::function<bool(const INPUT &)>;
  using desktop_fn_t = std::function<virtual_desktop_t()>;

  bool normalize_virtual_desktop(long pixel, long origin, long extent, long &normalized) noexcept;

  class mouse_touch_backend_t final: public touch_backend_t {
  public:
    explicit mouse_touch_backend_t(send_input_fn_t sender = {}, desktop_fn_t desktop = {});
    ~mouse_touch_backend_t() override;
    bool available() const noexcept override { return true; }
    bool touch_update(const touch_port_t &, const touch_input_t &) noexcept override;
    bool pen_update(const touch_port_t &, const pen_input_t &) noexcept override;
    void reset() noexcept override;
    const char *name() const noexcept override { return "mouse"; }
  private:
    bool move(const touch_port_t &, float, float, DWORD) noexcept;
    bool button(DWORD) noexcept;
    send_input_fn_t sender_;
    desktop_fn_t desktop_;
    mouse_touch_state_t state_;
  };
}
