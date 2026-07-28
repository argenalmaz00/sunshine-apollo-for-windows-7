#include "input_touch_hid.h"
#include "input_touch_hid_protocol.h"
#include "src/logging.h"
namespace platf::win_touch {
  hid_touch_backend_t::hid_touch_backend_t(std::string path): path_(path.begin(), path.end()) { std::lock_guard lock(mutex_); open_locked(); }
  hid_touch_backend_t::~hid_touch_backend_t() { reset(); std::lock_guard lock(mutex_); close_locked(); }
  bool hid_touch_backend_t::open_locked() noexcept {
    if (device_ != INVALID_HANDLE_VALUE) return true;
    if (std::chrono::steady_clock::now() < retry_after_) return false;
    device_ = CreateFileW(path_.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (device_ == INVALID_HANDLE_VALUE) retry_after_ = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    return device_ != INVALID_HANDLE_VALUE;
  }
  void hid_touch_backend_t::close_locked() noexcept { if (device_ != INVALID_HANDLE_VALUE) CloseHandle(device_); device_ = INVALID_HANDLE_VALUE; }
  bool hid_touch_backend_t::available() const noexcept { std::lock_guard lock(mutex_); return const_cast<hid_touch_backend_t *>(this)->open_locked(); }
  bool hid_touch_backend_t::write_locked(const void *data, DWORD size) noexcept {
    if (!open_locked()) return false; DWORD written = 0;
    if (!WriteFile(device_, data, size, &written, nullptr) || written != size) { close_locked(); retry_after_ = std::chrono::steady_clock::now() + std::chrono::seconds(5); return false; }
    return true;
  }
  bool hid_touch_backend_t::touch_update(const touch_port_t &, const touch_input_t &v) noexcept {
    std::lock_guard lock(mutex_); hid_protocol::packet_t p; p.kind = hid_protocol::kind_e::touch; p.pointer_id=v.pointerId; p.event_type=v.eventType; p.x=v.x; p.y=v.y; p.pressure=v.pressureOrDistance; p.major=v.contactAreaMajor; p.minor=v.contactAreaMinor; p.rotation=v.rotation; return write_locked(&p,sizeof(p));
  }
  bool hid_touch_backend_t::pen_update(const touch_port_t &, const pen_input_t &v) noexcept {
    std::lock_guard lock(mutex_); hid_protocol::packet_t p; p.kind = hid_protocol::kind_e::pen; p.event_type=v.eventType; p.tool_type=v.toolType; p.buttons=v.penButtons; p.x=v.x; p.y=v.y; p.pressure=v.pressureOrDistance; p.major=v.contactAreaMajor; p.minor=v.contactAreaMinor; p.rotation=v.rotation; p.tilt=v.tilt; return write_locked(&p,sizeof(p));
  }
  void hid_touch_backend_t::reset() noexcept { std::lock_guard lock(mutex_); hid_protocol::packet_t p; p.kind=hid_protocol::kind_e::reset; if (device_ != INVALID_HANDLE_VALUE) write_locked(&p,sizeof(p)); }
}
