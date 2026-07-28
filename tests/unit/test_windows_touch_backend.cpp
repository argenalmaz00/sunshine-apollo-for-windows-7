#ifdef _WIN32
#include <gtest/gtest.h>
#include "src/platform/windows/input_touch_backend.h"
#include "src/platform/windows/input_touch_mouse.h"
#include "third-party/moonlight-common-c/src/Limelight.h"

using namespace platf;
using namespace platf::win_touch;

#ifdef APOLLO_TOUCH_STANDALONE_TEST
boost::log::sources::severity_logger<int> verbose(0);
boost::log::sources::severity_logger<int> debug(1);
boost::log::sources::severity_logger<int> info(2);
boost::log::sources::severity_logger<int> warning(3);
boost::log::sources::severity_logger<int> error(4);
boost::log::sources::severity_logger<int> fatal(5);
boost::log::sources::severity_logger<int> tests(10);
#endif

TEST(WindowsTouchBackend, ParsesAllValuesAndUnknownFallsBackToAuto) {
  EXPECT_EQ(parse_touch_input_backend("auto"), touch_input_backend_e::auto_select);
  EXPECT_EQ(parse_touch_input_backend("synthetic_pointer"), touch_input_backend_e::synthetic_pointer);
  EXPECT_EQ(parse_touch_input_backend("mouse"), touch_input_backend_e::mouse);
  EXPECT_EQ(parse_touch_input_backend("virtual_hid"), touch_input_backend_e::virtual_hid);
  EXPECT_EQ(parse_touch_input_backend("disabled"), touch_input_backend_e::disabled);
  EXPECT_EQ(parse_touch_input_backend("invalid"), touch_input_backend_e::auto_select);
}

TEST(WindowsTouchBackend, NormalizesVirtualDesktopCoordinates) {
  long out = -1;
  ASSERT_TRUE(normalize_virtual_desktop(-1920, -1920, 3840, out)); EXPECT_EQ(out, 0);
  ASSERT_TRUE(normalize_virtual_desktop(1919, -1920, 3840, out)); EXPECT_EQ(out, 65535);
  ASSERT_TRUE(normalize_virtual_desktop(0, -1920, 3840, out)); EXPECT_NEAR(out, 32776, 1);
  EXPECT_FALSE(normalize_virtual_desktop(0, 0, 0, out));
}

TEST(WindowsTouchBackend, SingleContactAndResetReleaseMouse) {
  std::vector<INPUT> events;
  mouse_touch_backend_t backend([&](const INPUT &in) { events.push_back(in); return true; }, [] { return virtual_desktop_t {-1920, 0, 3840, 1080}; });
  touch_port_t port {-1920, 0, 3840, 1080};
  touch_input_t down {LI_TOUCH_EVENT_DOWN, 0, 7, .25f, .5f, 0, 0, 0};
  ASSERT_TRUE(backend.touch_update(port, down));
  ASSERT_EQ(events.size(), 1); EXPECT_TRUE(events[0].mi.dwFlags & MOUSEEVENTF_LEFTDOWN);
  auto second = down; second.pointerId = 8; backend.touch_update(port, second); EXPECT_EQ(events.size(), 1);
  auto move = down; move.eventType = LI_TOUCH_EVENT_MOVE; backend.touch_update(port, move); EXPECT_EQ(events.size(), 2);
  backend.reset(); ASSERT_EQ(events.size(), 3); EXPECT_TRUE(events.back().mi.dwFlags & MOUSEEVENTF_LEFTUP);
  backend.reset(); EXPECT_EQ(events.size(), 3);
}

TEST(WindowsTouchBackend, FactoryHandlesDisabledUnavailableHidAndAutoFallback) {
  EXPECT_EQ(create_touch_backend(touch_input_backend_e::disabled, "\\\\.\\NoSuchApolloTouchDevice"), nullptr);
  EXPECT_EQ(create_touch_backend(touch_input_backend_e::synthetic_pointer, "\\\\.\\NoSuchApolloTouchDevice"), nullptr);
  EXPECT_EQ(create_touch_backend(touch_input_backend_e::virtual_hid, "\\\\.\\NoSuchApolloTouchDevice"), nullptr);
  auto automatic = create_touch_backend(touch_input_backend_e::auto_select, "\\\\.\\NoSuchApolloTouchDevice");
  ASSERT_NE(automatic, nullptr);
  EXPECT_STREQ(automatic->name(), "mouse");
}

TEST(WindowsTouchBackend, PenHoverMovesWithoutPressingMouseButton) {
  std::vector<INPUT> events;
  mouse_touch_backend_t backend([&](const INPUT &in) { events.push_back(in); return true; }, [] { return virtual_desktop_t {0, 0, 1920, 1080}; });
  touch_port_t port {0, 0, 1920, 1080};
  pen_input_t hover {LI_TOUCH_EVENT_HOVER, LI_TOOL_TYPE_PEN, 0, LI_TILT_UNKNOWN, LI_ROT_UNKNOWN, .5f, .5f, 0, 0, 0};
  ASSERT_TRUE(backend.pen_update(port, hover));
  ASSERT_EQ(events.size(), 1);
  EXPECT_TRUE(events[0].mi.dwFlags & MOUSEEVENTF_MOVE);
  EXPECT_FALSE(events[0].mi.dwFlags & MOUSEEVENTF_LEFTDOWN);
}

TEST(WindowsTouchBackend, UpWithoutDownAndDisconnectAreSafe) {
  std::vector<INPUT> events;
  mouse_touch_backend_t backend([&](const INPUT &in) { events.push_back(in); return true; }, [] { return virtual_desktop_t {0, 0, 1920, 1080}; });
  touch_port_t port {0, 0, 1920, 1080};
  touch_input_t up {LI_TOUCH_EVENT_UP, 0, 1, .5f, .5f, 0, 0, 0};
  EXPECT_TRUE(backend.touch_update(port, up)); EXPECT_TRUE(events.empty());
  up.eventType = LI_TOUCH_EVENT_DOWN; backend.touch_update(port, up);
  up.eventType = LI_TOUCH_EVENT_CANCEL_ALL; backend.touch_update(port, up);
  ASSERT_GE(events.size(), 2); EXPECT_TRUE(events.back().mi.dwFlags & MOUSEEVENTF_LEFTUP);
}
#endif
