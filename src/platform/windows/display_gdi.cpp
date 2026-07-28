#include "display.h"

#include <algorithm>
#include <chrono>
#include <thread>

#include <dwmapi.h>

#include "src/logging.h"
#include "misc.h"
#include "win7_compat.h"

namespace platf::dxgi {
  display_gdi_ram_t::~display_gdi_ram_t() {
    if (memory_dc && previous_bitmap && previous_bitmap != HGDI_ERROR) {
      SelectObject(memory_dc, previous_bitmap);
    }
    if (capture_bitmap) DeleteObject(capture_bitmap);
    if (memory_dc) DeleteDC(memory_dc);
    if (screen_dc) DeleteDC(screen_dc);
  }

  int display_gdi_ram_t::init(const ::video::config_t &config, const std::string &display_name) {
    // The base capture loop uses this only to detect display changes. GDI itself does not require DXGI.
    if (!factory) {
      const auto factory_status = CreateDXGIFactory1(IID_IDXGIFactory1, (void **) &factory);
      if (FAILED(factory_status)) {
        BOOST_LOG(warning) << "DXGI factory is unavailable; Win7 GDI capture will continue without display-change notifications [0x"
                           << util::hex(factory_status).to_string_view() << "].";
      }
    }

    DISPLAY_DEVICEW selected {};
    selected.cb = sizeof(selected);
    bool found = false;
    DISPLAY_DEVICEW first_attached {};
    first_attached.cb = sizeof(first_attached);
    bool have_first = false;

    for (DWORD index = 0;; ++index) {
      DISPLAY_DEVICEW candidate {};
      candidate.cb = sizeof(candidate);
      if (!EnumDisplayDevicesW(nullptr, index, &candidate, 0)) break;
      if (!(candidate.StateFlags & DISPLAY_DEVICE_ATTACHED_TO_DESKTOP)) continue;
      if (!have_first) {
        first_attached = candidate;
        have_first = true;
      }
      const auto candidate_name = to_utf8(candidate.DeviceName);
      if ((!display_name.empty() && candidate_name == display_name) ||
          (display_name.empty() && (candidate.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE))) {
        selected = candidate;
        found = true;
        break;
      }
    }

    if (!found && have_first) {
      selected = first_attached;
      found = true;
      if (!display_name.empty()) BOOST_LOG(warning) << "Requested display was not found; using the first attached Win7 display.";
    }
    if (!found) {
      BOOST_LOG(error) << "No attached display was found through EnumDisplayDevicesW.";
      return -1;
    }

    DEVMODEW mode {};
    mode.dmSize = sizeof(mode);
    if (!EnumDisplaySettingsExW(selected.DeviceName, ENUM_CURRENT_SETTINGS, &mode, 0) || mode.dmPelsWidth == 0 || mode.dmPelsHeight == 0) {
      BOOST_LOG(error) << "Failed to query the current Win7 display mode [" << GetLastError() << "]";
      return -1;
    }

    output_device_name = selected.DeviceName;
    width = static_cast<int>(mode.dmPelsWidth);
    height = static_cast<int>(mode.dmPelsHeight);
    width_before_rotation = width;
    height_before_rotation = height;
    capture_origin_x = mode.dmPosition.x;
    capture_origin_y = mode.dmPosition.y;
    env_width = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    env_height = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    offset_x = mode.dmPosition.x - GetSystemMetrics(SM_XVIRTUALSCREEN);
    offset_y = mode.dmPosition.y - GetSystemMetrics(SM_YVIRTUALSCREEN);
    display_rotation = DXGI_MODE_ROTATION_UNSPECIFIED;
    capture_format = DXGI_FORMAT_B8G8R8A8_UNORM;
    client_frame_rate = std::max(1, config.framerate);
    const UINT refresh = mode.dmDisplayFrequency > 1 ? mode.dmDisplayFrequency : static_cast<UINT>(client_frame_rate);
    display_refresh_rate = {refresh, 1};
    display_refresh_rate_rounded = static_cast<int>(refresh);
    img_info.RowPitch = static_cast<UINT>(width * 4);
    if (!timer || !*timer) {
      BOOST_LOG(error) << "Uninitialized Win7 GDI capture timer";
      return -1;
    }

    // These GDI objects are expensive. Keep one top-down DIB for the entire capture
    // session instead of recreating a DC/bitmap for every frame.
    screen_dc = CreateDCW(L"DISPLAY", output_device_name.c_str(), nullptr, nullptr);
    memory_dc = screen_dc ? CreateCompatibleDC(screen_dc) : nullptr;
    BITMAPINFO bitmap_info {};
    bitmap_info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bitmap_info.bmiHeader.biWidth = width;
    bitmap_info.bmiHeader.biHeight = -height;
    bitmap_info.bmiHeader.biPlanes = 1;
    bitmap_info.bmiHeader.biBitCount = 32;
    bitmap_info.bmiHeader.biCompression = BI_RGB;
    capture_bitmap = memory_dc ? CreateDIBSection(screen_dc, &bitmap_info, DIB_RGB_COLORS, &capture_bits, nullptr, 0) : nullptr;
    previous_bitmap = capture_bitmap ? SelectObject(memory_dc, capture_bitmap) : nullptr;
    if (!screen_dc || !memory_dc || !capture_bitmap || !capture_bits || !previous_bitmap || previous_bitmap == HGDI_ERROR) {
      BOOST_LOG(error) << "Failed to allocate persistent Win7 GDI capture resources [" << GetLastError() << "]";
      return -1;
    }

    platf::win7::log_profile_once();
    BOOST_LOG(warning) << "Using optimized Windows 7 GDI BitBlt capture fallback on " << to_utf8(output_device_name)
                       << " [" << width << "x" << height << "] (persistent DIB, SDR only).";
    return 0;
  }

  bool display_gdi_ram_t::is_hdr() { return false; }

  bool display_gdi_ram_t::get_hdr_metadata(SS_HDR_METADATA &metadata) {
    std::memset(&metadata, 0, sizeof(metadata));
    return false;
  }

  capture_e display_gdi_ram_t::snapshot(const pull_free_image_cb_t &pull_free_image_cb,
                                        std::shared_ptr<platf::img_t> &img_out,
                                        std::chrono::milliseconds timeout,
                                        bool cursor_visible) {
    // A 200 ms timeout makes sense for Desktop Duplication, which wakes on a new
    // frame. GDI has no such event, so never sleep longer than one frame interval.
    if (timeout.count() > 0) {
      const auto requested_wait = std::chrono::duration_cast<std::chrono::nanoseconds>(timeout);
      const auto frame_wait = std::chrono::nanoseconds(1s) / std::max(1, client_frame_rate);
      timer->sleep_for(std::min(requested_wait, frame_wait));
    }

    const auto now = std::chrono::steady_clock::now();
    if (last_mode_check.time_since_epoch().count() == 0 || now - last_mode_check >= std::chrono::seconds(1)) {
      last_mode_check = now;
      DEVMODEW current_mode {};
      current_mode.dmSize = sizeof(current_mode);
      if (!EnumDisplaySettingsExW(output_device_name.c_str(), ENUM_CURRENT_SETTINGS, &current_mode, 0) ||
          current_mode.dmPelsWidth != static_cast<DWORD>(width) ||
          current_mode.dmPelsHeight != static_cast<DWORD>(height) ||
          current_mode.dmPosition.x != capture_origin_x ||
          current_mode.dmPosition.y != capture_origin_y) {
        BOOST_LOG(info) << "Win7 GDI display mode changed or disappeared; reinitializing capture.";
        return capture_e::reinit;
      }
    }

    if (!pull_free_image_cb(img_out)) return capture_e::interrupted;

    auto *img = static_cast<img_t *>(img_out.get());
    img_info.RowPitch = width * 4;
    if (complete_img(img, false)) return capture_e::error;

    // Explorer icon drag images, menus and other composed windows are layered on
    // Windows 7. SRCCOPY alone omits those regions and makes the stream appear to
    // update only in parts. Flush DWM first and request the complete composed frame.
    BOOL composition_enabled = FALSE;
    if (SUCCEEDED(DwmIsCompositionEnabled(&composition_enabled)) && composition_enabled) {
      DwmFlush();
    }
    const BOOL copied = BitBlt(memory_dc, 0, 0, width, height, screen_dc, 0, 0, SRCCOPY | CAPTUREBLT);
    if (!copied) {
      BOOST_LOG(error) << "GDI BitBlt capture failed [" << GetLastError() << "]";
      return capture_e::error;
    }

    if (cursor_visible) {
      CURSORINFO cursor_info {};
      cursor_info.cbSize = sizeof(cursor_info);
      if (GetCursorInfo(&cursor_info) && (cursor_info.flags & CURSOR_SHOWING) != 0 && cursor_info.hCursor) {
        ICONINFO icon_info {};
        if (GetIconInfo(cursor_info.hCursor, &icon_info)) {
          const int cursor_x = cursor_info.ptScreenPos.x - capture_origin_x - static_cast<int>(icon_info.xHotspot);
          const int cursor_y = cursor_info.ptScreenPos.y - capture_origin_y - static_cast<int>(icon_info.yHotspot);
          DrawIconEx(memory_dc, cursor_x, cursor_y, cursor_info.hCursor, 0, 0, 0, nullptr, DI_NORMAL);
          if (icon_info.hbmMask) DeleteObject(icon_info.hbmMask);
          if (icon_info.hbmColor) DeleteObject(icon_info.hbmColor);
        }
      }
    }

    GdiFlush();
    std::memcpy(img->data, capture_bits, static_cast<size_t>(height) * img_info.RowPitch);
    img->frame_timestamp = std::chrono::steady_clock::now();
    if (!first_frame_logged) {
      first_frame_logged = true;
      BOOST_LOG(info) << "Windows 7 GDI captured first frame [" << width << "x" << height
                      << ", pitch " << img_info.RowPitch << "].";
    }
    return capture_e::ok;
  }

  capture_e display_gdi_ram_t::release_snapshot() { return capture_e::ok; }
}
