#include "input_touch_mouse.h"
#include <algorithm>
#include <cmath>
#include "src/logging.h"
#include "third-party/moonlight-common-c/src/Limelight.h"

namespace platf::win_touch {
  bool normalize_virtual_desktop(long pixel, long origin, long extent, long &out) noexcept {
    if (extent <= 1) return false;
    const auto clamped = std::clamp<long long>(pixel, origin, (long long) origin + extent - 1);
    out = (long) std::llround((clamped - origin) * 65535.0 / (extent - 1));
    return true;
  }

  static bool system_send(const INPUT &value) {
    INPUT copy = value;
    return SendInput(1, &copy, sizeof(copy)) == 1;
  }

  static virtual_desktop_t system_desktop() { return { GetSystemMetrics(SM_XVIRTUALSCREEN), GetSystemMetrics(SM_YVIRTUALSCREEN), GetSystemMetrics(SM_CXVIRTUALSCREEN), GetSystemMetrics(SM_CYVIRTUALSCREEN) }; }
  mouse_touch_backend_t::mouse_touch_backend_t(send_input_fn_t sender, desktop_fn_t desktop): sender_(sender ? std::move(sender) : system_send), desktop_(desktop ? std::move(desktop) : system_desktop) {}
  mouse_touch_backend_t::~mouse_touch_backend_t() { reset(); }

  bool mouse_touch_backend_t::move(const touch_port_t &port, float x, float y, DWORD extra) noexcept {
    const auto desktop = desktop_();
    long nx, ny;
    const long px = (long) std::llround(port.offset_x + x * port.width);
    const long py = (long) std::llround(port.offset_y + y * port.height);
    if (!normalize_virtual_desktop(px, desktop.x, desktop.width, nx) || !normalize_virtual_desktop(py, desktop.y, desktop.height, ny)) {
      BOOST_LOG(warning) << "Cannot inject touch as mouse: invalid virtual desktop dimensions";
      return false;
    }
    INPUT in {}; in.type = INPUT_MOUSE; in.mi.dx = nx; in.mi.dy = ny;
    in.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_VIRTUALDESK | extra;
    return sender_(in);
  }

  bool mouse_touch_backend_t::button(DWORD flag) noexcept {
    INPUT in {}; in.type = INPUT_MOUSE; in.mi.dwFlags = flag;
    return sender_(in);
  }

  bool mouse_touch_backend_t::touch_update(const touch_port_t &port, const touch_input_t &touch) noexcept {
    try {
      if (touch.eventType == LI_TOUCH_EVENT_CANCEL_ALL) { reset(); return true; }
      if (!state_.active) {
        if (touch.eventType != LI_TOUCH_EVENT_DOWN) return true;
        state_.active = true; state_.pointer_id = touch.pointerId;
      } else if (state_.pointer_id != touch.pointerId) {
        return true;
      }
      if (touch.eventType == LI_TOUCH_EVENT_DOWN) {
        if (!move(port, touch.x, touch.y, state_.left_button_down ? 0 : MOUSEEVENTF_LEFTDOWN)) { reset(); return false; }
        state_.left_button_down = true;
      } else if (touch.eventType == LI_TOUCH_EVENT_MOVE || touch.eventType == LI_TOUCH_EVENT_HOVER) {
        if (!move(port, touch.x, touch.y, 0)) { reset(); return false; }
      } else if (touch.eventType == LI_TOUCH_EVENT_UP || touch.eventType == LI_TOUCH_EVENT_CANCEL || touch.eventType == LI_TOUCH_EVENT_HOVER_LEAVE) {
        move(port, touch.x, touch.y, 0);
        if (state_.left_button_down) button(MOUSEEVENTF_LEFTUP);
        state_ = {};
      }
      return true;
    } catch (...) { reset(); return false; }
  }

  bool mouse_touch_backend_t::pen_update(const touch_port_t &port, const pen_input_t &pen) noexcept {
    // Unlike touch, pen hover is meaningful without an active contact.
    if (!state_.active && (pen.eventType == LI_TOUCH_EVENT_HOVER || pen.eventType == LI_TOUCH_EVENT_HOVER_LEAVE)) {
      return move(port, pen.x, pen.y, 0);
    }
    touch_input_t touch {pen.eventType, pen.rotation, 0, pen.x, pen.y, pen.pressureOrDistance, pen.contactAreaMajor, pen.contactAreaMinor};
    return touch_update(port, touch);
  }

  void mouse_touch_backend_t::reset() noexcept {
    if (state_.left_button_down) button(MOUSEEVENTF_LEFTUP);
    state_ = {};
  }
}
