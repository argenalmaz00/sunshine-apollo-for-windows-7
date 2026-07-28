#pragma once

#include <windows.h>

namespace platf::win7 {
  bool enabled() noexcept;
  bool set_process_dpi_awareness() noexcept;
  ULONGLONG monotonic_milliseconds() noexcept;
  void log_profile_once();
}
