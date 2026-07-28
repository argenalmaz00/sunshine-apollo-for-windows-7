# Test results

The user tested the current port on a real Windows 7 SP1 x64 system. Docker/Wine
results are build validation only. The user confirms stable streaming, complete
screen updates (including moved Explorer icons), a visible tray icon, and system
audio on the Moonlight client.

| Test | Status | Evidence / limitation |
| - | - | - |
| Web UI build | PASS | Vite 6.3.6 production build completed in Docker |
| Native Win7-target compilation/link | PASS | MinGW-w64 via Wine in Docker; `sunshine.exe` linked successfully |
| PE import audit | PASS | 6 release PE files; 0 unsupported findings; normal and delay-load tables checked; delay descriptors: 0; no GetHostNameW, SetDefaultDllDirectories, modern touch APIs, WaitOnAddress or API-set imports |
| Launch as application | PASS | User-provided real Win7 log shows Apollo started and served the Web UI without a missing-entry-point loader failure |
| Launch as service | NOT TESTED | Requires clean Win7 SP1 x64 VM |
| Web UI / HTTPS | PASS | User reports that the site works on real Win7; log shows the HTTPS control plane started |
| Client connection / pairing | PASS | User reports that Apollo accepts clients on real Win7 |
| Application list | PASS | User reports that the game/application list is available on real Win7 |
| Application launch / command scripts | PASS | User confirms the repaired stable workflow on real Win7; process creation avoids `PROC_THREAD_ATTRIBUTE_JOB_LIST` |
| Keyboard / mouse | PASS | User confirms normal interactive input on real Win7; touch state/normalization/reset tests also pass under Wine |
| Virtual gamepad | NOT SUPPORTED ON TEST SYSTEM | ViGEmBus is not installed. Apollo now logs one non-fatal warning and leaves keyboard/mouse available |
| System audio / stereo | PASS | User confirms that the native-format OBS-derived WASAPI build sends system audio to the Moonlight client |
| Physical-display discovery | PASS | Confirmed by the user on real Windows 7 |
| GDI BitBlt capture | PASS | User confirms stable high-quality streaming and complete screen updates on real Windows 7 |
| H.264 software encoding | PASS | Stable high-quality stream confirmed by the user; no formal FPS/latency benchmark recorded |
| NVENC / AMF / Intel QSV / HEVC | NOT TESTED | Requires compatible physical GPU, Win7 driver and client |
| Virtual display | NOT SUPPORTED ON WINDOWS 7 | SudoVDA uses IddCx/UMDF 2.25 |
| HDR / AV1 | NOT SUPPORTED ON WINDOWS 7 | Win7 desktop/capture and current driver constraints |
| Multi-monitor / lock / reconnect / resolution changes | PARTIAL | Normal physical-display streaming is confirmed; multi-monitor, lock and topology-change cases were not separately tested |

## Automated touch tests

`ctest --test-dir build-win7-tests/tests -R windows_touch_backend --output-on-failure`: **PASS**, 1/1 CTest target. The target contains six GoogleTest cases covering all parser values and unknown input, virtual desktop normalization (including negative origin), down/move/up/cancel/reset, second-contact suppression, pen hover, disabled backend, unavailable explicit HID, and automatic HID-to-mouse selection.

The repository-wide `test_sunshine` target is currently **FAIL (pre-existing upstream test/source mismatch)**: `tests/unit/test_http_pairing.cpp` calls a four-argument `clientpairingsecret`, while `src/nvhttp.h` declares three arguments. This is unrelated to the touch changes and is reported rather than hidden.


## Real Windows 7 failure evidence addressed in the rebuilt release

The previous real-Win7 log showed repeated `QueryDisplayConfig` / `ERROR_NOT_SUPPORTED` failures, an empty display list, repeated incompatible SudoVDA probes, HLSL rejection of `SV_ViewportArrayIndex`, and the resulting platform/output-device failures. The configured command also did not execute, and missing ViGEmBus was reported as fatal.

The rebuilt release bypasses libdisplaydevice display management on Win7, enumerates a physical monitor through Win7 APIs, initializes GDI capture without DXGI Desktop Duplication, excludes only the incompatible YUV444 viewport shader, disables SudoVDA probing, uses a legacy Win7 process-creation/job-assignment path, and treats missing ViGEmBus as a non-fatal loss of gamepad input. These changes compile and pass the PE audit, but capture, encoding and scripts are not marked PASS until the rebuilt binary is run again on real Win7.


## Pairing crash regression (2026-07-28)

A real Windows 7 run exposed a post-PIN crash. The successful `clientpairingsecret` path erased its `pair_session_t` from `map_id_sess` and then passed the dangling reference to `remove_session`, causing a use-after-free/double erase. Session cleanup now happens exactly once after authorization. The previously stale pairing test was updated to the current three-argument API and isolated with `FRESH_STATE`.

`test_sunshine.exe --gtest_filter="*Pairing*"`: **PASS**, 9/9 tests under Wine. This covers successful pairing, invalid PIN-derived exchange, invalid challenge/signature, empty values and out-of-order calls. Real Windows 7 confirmation is still required.


## Real Win7 RTSP / first-frame test (2026-07-28)

The user-provided real-Win7 log confirms successful pairing, application enumeration/launch request, RTSP session creation, `CLIENT CONNECTED`, physical `DISPLAY1` discovery, GDI selection, and libx264 H.264 initialization. Audio continued non-fatally without a default endpoint. The process then crashed before any captured-frame message. Code audit found `display_base_t::capture()` unconditionally dereferenced the DXGI factory although the GDI backend intentionally bypassed DXGI initialization. The rebuilt GDI backend initializes a factory when available and the capture loop safely tolerates its absence. A first-frame marker was added. Real Win7 retest remains required; success is indicated by `Windows 7 GDI captured first frame`.

The Win7 profile now probes only the software encoder because the GDI system-memory backend cannot feed Apollo hardware encoder paths. This removes repeated NVENC/QSV/AMF failures and the approximately five-second pre-RTSP delay seen in the log.

## 2026-07-28 maintenance build

- Docker/MinGW Win7 target build with system tray enabled: **PASS**.
- PE import audit: **PASS** (6 PE files, 0 unsupported imports).
- Touch backend CTest under Wine: **PASS** (1/1).
- Pairing tests under Wine: **PASS** (9/9).
- GDI cursor overlay, Explorer tray icon, display reconnect, and WASAPI endpoint fallback on a real Windows 7 host: **NOT TESTED** for this new build; the preceding GDI streaming build was reported stable by the user.

## Cursor/performance/UI rebuild (2026-07-28)

- Production Web UI build: **PASS** (143 modules).
- Full Docker MinGW-w64 compile and link: **PASS**.
- Recursive PE audit after packaging: **PASS**; no forbidden Win8/10 touch, DPI, resolver, synchronization, API-set, UCRT, or debug-runtime import.
- Win7 target object selection: **PASS**; `virtual_display_win7_stub.cpp` is present and real `virtual_display.cpp` is absent.
- Packaged virtual driver files (`.sys`, `.cat`, `.inf`, `.cer`): **none**.
- Cursor stability and throughput on real Windows 7 hardware: **NOT TESTED** for this exact binary; the code removes the identified duplicate-cursor and 200 ms pacing paths, but measured FPS must come from a host retest.
- HDR: **NOT SUPPORTED ON WINDOWS 7** and deliberately forced to SDR.
- Physical-endpoint WASAPI audio: **NOT TESTED** for this exact binary.

## Audio/composition/tray rebuild (2026-07-28)

- `src/platform/windows/audio.cpp` Win7 timer polling/direct endpoint path: **COMPILE PASS**.
- Full-frame GDI `SRCCOPY | CAPTUREBLT` with DWM synchronization: **COMPILE PASS**.
- `system_tray.cpp` and `third-party/tray/src/tray_windows.c` included in the Win7 executable: **COMPILE PASS**.
- Full native link: **PASS**.
- Recursive PE import audit: **PASS**, 6 PE files and 0 unsupported findings.
- Explorer icon dragging/full-frame updates and tray visibility: **PASS on real Windows 7**, confirmed by the user.
- Audio: **FAIL on the preceding binary**; new render-clock build requires retest.


## Win7 WASAPI render-clock rebuild (2026-07-28)

- Full static audit of the Apollo capture-to-Opus path: **PASS**; no Windows 8/10 audio interface is required.
- Microsoft pre-1703 event-driven silent-render-clock workaround: **COMPILE PASS**.
- Timer polling retained as a safe fallback: **COMPILE PASS**.
- One-shot no-packet versus silent-packet diagnostics: **COMPILE PASS**.
- Real Windows 7 non-silent stream audio: **NOT TESTED for this exact binary**.
- Full-screen updates and tray icon: **PASS on real Windows 7**, confirmed by the user.


## OBS 27.2.4 native-format audio rebuild (2026-07-28)

- Official OBS Studio 27.2.4 `win-wasapi` source audit: **PASS**.
- Native `GetMixFormat()` Win7 loopback path: **COMPILE PASS**.
- Apollo-side conversion from native rate to Moonlight 48 kHz: **COMPILE PASS**.
- Existing Windows 10/11 code path remains conditionally unchanged.
- Real Windows 7 client audio: **PASS**, confirmed by the user with this build.

## Stable user acceptance (2026-07-28)

- Startup, Web UI, PIN pairing and application launch: **PASS**.
- Complete-frame GDI streaming, cursor and tray: **PASS**.
- Native-format WASAPI system audio on the Moonlight client: **PASS**.
- Full portable-folder SHA-256 verification: **PASS**.
- Recursive PE audit: **PASS**, 6 files and 0 unsupported imports.
- SudoVDA virtual display and HDR: **NOT SUPPORTED ON WINDOWS 7**.

## Session crash containment rebuild (2026-07-28)

- User observed an intermittent frozen last frame followed by Windows exception
  `0x40000015` (`STATUS_FATAL_APP_EXIT`); input/control remained active briefly.
- Win7 audio resampler buffer/consumption bounds: **COMPILE PASS**.
- Audio capture and Opus encoder exception containment: **COMPILE PASS**.
- Video worker exception containment: **COMPILE PASS**.
- Failure policy: log on the Apollo server, stop only the affected session, keep
  the host process available for a new connection.
- Real Windows 7 reproduction and confirmation: **RETEST REQUIRED**.
