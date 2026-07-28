#include "win7_compat.h"

#include <mutex>

#include "src/logging.h"

namespace platf::win7 {
  bool enabled() noexcept {
#ifdef APOLLO_WINDOWS7_PORT
    return true;
#else
    return false;
#endif
  }

  bool set_process_dpi_awareness() noexcept {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (!user32) {
      return false;
    }

    using modern_fn = BOOL(WINAPI *)(HANDLE);
    auto modern = reinterpret_cast<modern_fn>(GetProcAddress(user32, "SetProcessDpiAwarenessContext"));
    if (modern && modern(reinterpret_cast<HANDLE>(-4))) {
      return true;
    }

    using legacy_fn = BOOL(WINAPI *)();
    auto legacy = reinterpret_cast<legacy_fn>(GetProcAddress(user32, "SetProcessDPIAware"));
    return legacy && legacy();
  }

  ULONGLONG monotonic_milliseconds() noexcept {
    // GetTickCount64 is present on Windows 7. Resolve it dynamically so an
    // accidental older target still gets a safe, wrap-extended fallback.
    using tick64_fn = ULONGLONG(WINAPI *)();
    static auto tick64 = reinterpret_cast<tick64_fn>(
      GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetTickCount64"));
    if (tick64) {
      return tick64();
    }

    static std::mutex lock;
    static DWORD previous = 0;
    static ULONGLONG high = 0;
    std::lock_guard<std::mutex> guard(lock);
    const DWORD current = GetTickCount();
    if (current < previous) {
      high += (ULONGLONG {1} << 32);
    }
    previous = current;
    return high | current;
  }

  void log_profile_once() {
    static std::once_flag once;
    std::call_once(once, []() {
      BOOST_LOG(warning) << "Windows 7 compatibility profile active: WGC, HDR, AV1 and SudoVDA are unavailable; GDI capture fallback may increase latency and CPU use.";
    });
  }
}
