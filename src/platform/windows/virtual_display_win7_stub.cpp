#include "virtual_display.h"

#include "src/logging.h"

namespace VDISPLAY {
  HANDLE SUDOVDA_DRIVER_HANDLE = INVALID_HANDLE_VALUE;

  LONG getDeviceSettings(const wchar_t *, DEVMODEW &) { return ERROR_NOT_SUPPORTED; }
  LONG changeDisplaySettings(const wchar_t *, int, int, int) { return ERROR_NOT_SUPPORTED; }
  LONG changeDisplaySettings2(const wchar_t *, int, int, int, bool) { return ERROR_NOT_SUPPORTED; }
  std::wstring getPrimaryDisplay() { return {}; }
  bool setPrimaryDisplay(const wchar_t *) { return false; }
  bool getDisplayHDRByName(const wchar_t *) { return false; }
  bool setDisplayHDRByName(const wchar_t *, bool) { return false; }
  void closeVDisplayDevice() {}

  DRIVER_STATUS openVDisplayDevice() {
    static bool logged = false;
    if (!logged) {
      logged = true;
      BOOST_LOG(info) << "Virtual display support is disabled in the Windows 7 build.";
    }
    return DRIVER_STATUS::FAILED;
  }

  bool startPingThread(std::function<void()>) { return false; }
  bool setRenderAdapterByName(const std::wstring &) { return false; }
  std::wstring createVirtualDisplay(const char *, const char *, uint32_t, uint32_t, uint32_t, const GUID &) { return {}; }
  bool removeVirtualDisplay(const GUID &) { return false; }
  std::vector<std::wstring> matchDisplay(std::wstring) { return {}; }
}
