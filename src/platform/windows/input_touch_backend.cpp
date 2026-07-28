#include "input_touch_backend.h"
#include "input_touch_hid.h"
#include "input_touch_mouse.h"
#include "src/logging.h"
namespace platf::win_touch {
  touch_input_backend_e parse_touch_input_backend(const std::string &v) noexcept {
    if (v == "auto") return touch_input_backend_e::auto_select;
    if (v == "synthetic_pointer") return touch_input_backend_e::synthetic_pointer;
    if (v == "mouse") return touch_input_backend_e::mouse;
    if (v == "virtual_hid") return touch_input_backend_e::virtual_hid;
    if (v == "disabled") return touch_input_backend_e::disabled;
    BOOST_LOG(warning) << "Unknown touch_input_backend '" << v << "'; using auto";
    return touch_input_backend_e::auto_select;
  }
  std::unique_ptr<touch_backend_t> create_touch_backend(touch_input_backend_e requested, const std::string &path) {
    if (requested == touch_input_backend_e::disabled || requested == touch_input_backend_e::synthetic_pointer) return {};
    if (requested == touch_input_backend_e::virtual_hid || requested == touch_input_backend_e::auto_select) {
      auto hid = std::make_unique<hid_touch_backend_t>(path);
      if (hid->available()) { BOOST_LOG(info) << "Touch input backend: virtual_hid"; return hid; }
      if (requested == touch_input_backend_e::virtual_hid) { BOOST_LOG(error) << "Virtual HID touch device is unavailable; touch input disabled"; return {}; }
    }
    BOOST_LOG(info) << "Touch input backend: mouse";
    return std::make_unique<mouse_touch_backend_t>();
  }
}
