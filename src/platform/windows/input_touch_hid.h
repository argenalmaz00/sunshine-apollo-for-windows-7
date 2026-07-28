#pragma once
#include <Windows.h>
#include <chrono>
#include <mutex>
#include "input_touch_backend.h"
namespace platf::win_touch {
  class hid_touch_backend_t final: public touch_backend_t {
  public:
    explicit hid_touch_backend_t(std::string path); ~hid_touch_backend_t() override;
    bool available() const noexcept override;
    bool touch_update(const touch_port_t &, const touch_input_t &) noexcept override;
    bool pen_update(const touch_port_t &, const pen_input_t &) noexcept override;
    void reset() noexcept override;
    const char *name() const noexcept override { return "virtual_hid"; }
  private:
    bool open_locked() noexcept; bool write_locked(const void *, DWORD) noexcept; void close_locked() noexcept;
    std::wstring path_; mutable std::mutex mutex_; HANDLE device_ {INVALID_HANDLE_VALUE};
    std::chrono::steady_clock::time_point retry_after_ {};
  };
}
