# Apollo Windows 7 x64 compatibility report

Unofficial port of the official `https://github.com/ClassicOldSong/Apollo.git`, based on commit `adc5c5a0bd80831ce495434bb16aee2cd4175fb8` (`master`, 2026-05-21T18:31:13+08:00, `v0.4.8-24-gadc5c5a0`). This is not official Apollo Windows 7 support.

## Architecture

The Win7 profile keeps networking, HTTPS/OpenSSL, Web UI, pairing, process launch, WASAPI, input, and encoders in the build. Touch and pen use a per-client backend factory: modern Synthetic Pointer when available, otherwise a compatible Virtual HID userspace adapter or single-contact SendInput mouse emulation. WGC and WindowsApp are removed only from the Win7 compilation profile. Because Desktop Duplication starts at Windows 8, Win7 capture uses a clearly logged GDI BitBlt system-memory backend. It discovers and opens physical displays directly through `EnumDisplayDevicesW`, `EnumDisplaySettingsExW`, and `CreateDCW`, without requiring a DXGI output. SudoVDA is not repackaged because its INF declares UMDF 2.25 and IddCx0102.

## Dependency assessment

| Dependency | Source version | Win7 assessment | Action / risk |
| - | - | - | - |
| Boost | 1.89.0 | Must pass PE audit | MINGW64/MSVCRT package; no silent downgrade |
| OpenSSL | MSYS2 package recorded in build-info | Must pass PE audit | HTTPS and certificate validation retained |
| FFmpeg/x264/x265/SVT-AV1 | Apollo build-deps commit `a9a7f8…` | Static archive provenance must pass final import audit | No prebuilt Apollo executable used; AV1 disabled by capability on Win7 |
| libcurl (WinSSL build) | MSYS2 package recorded in build-info | Must pass PE audit | HTTPS retained |
| miniupnpc | MSYS2 package recorded in build-info | Expected compatible; audit required | No downgrade |
| ViGEmClient | `8d71f674…` | Client compiles; bus driver compatibility unverified | Apollo runs without gamepad; no unverified driver binary is bundled |
| SudoVDA | packaged INF 1.10.9.289 | Incompatible: IddCx/UMDF 2.25 | Excluded from Win7 release |
| Web UI | Vue 3.5.22, Vite 6.3.6 | Browser-dependent | Built from lockfile in Docker |

## Weighted functionality

The stable build was tested on real Windows 7 SP1 x64. The user confirms startup,
Web UI, pairing, application launch, input, complete-frame streaming, cursor, tray,
and system audio on the client. No arbitrary percentage is reported without
repeatable latency/FPS/quality benchmarks.

| Подсистема | Вес | Сохранено | Вклад |
| - | -: | -: | -: |
| Сетевой стриминг | 20% | PASS: stable media streaming confirmed on real Win7 | Не измерено |
| Захват изображения | 20% | PASS on real Win7: stable complete-frame GDI streaming confirmed by user | Не измерено |
| Аппаратное кодирование | 15% | Требуется GPU/driver test | Не измерено |
| Аудио | 10% | PASS: system audio reaches the Moonlight client | Не измерено |
| Управление | 10% | PASS for keyboard/mouse; touch mouse fallback implemented; Virtual HID requires external signed driver | Не измерено |
| Web UI и pairing | 10% | Web UI and client acceptance confirmed on real Win7 | Не измерено |
| Запуск приложений | 5% | PASS on the tested real-Win7 workflow | Не измерено |
| Виртуальный дисплей | 5% | 0% | 0% |
| Дополнительные функции | 5% | Требуется тестирование | Не измерено |

Общая сохранённая функциональность: **не измерено — требуется тестирование**.
Основной Moonlight-стриминг: **не измерено**.
Дополнительные функции Apollo: **не измерено**.
Полная совместимость с оригинальной версией: **нет; численная оценка не измерена**.

## Touch backend assessment

- `synthetic_pointer`: original Apollo behavior retained on supported Windows and APIs are resolved dynamically from user32.
- `mouse`: Windows 7-compatible `SendInput` path, one active contact, virtual-desktop coordinate normalization, pen hover movement, and guaranteed left-button release on reset/disconnect. Native multitouch, pressure, contact geometry and pen tilt are not representable.
- `virtual_hid`: userspace versioned adapter only. The Apollo repository contains no compatible virtual HID touchscreen driver, device GUID or established IOCTL/report protocol. A separately installed signed driver implementing the documented protocol is required.
- `auto`: capability/device based selection; failure is non-fatal and falls back to mouse.

No percentage is assigned to touch fidelity or latency without measurements on a clean Windows 7 system.


## Real Windows 7 findings and current disposition

- `GetHostNameW` and `GetDpiForSystem` loader failures are absent from rebuilt PE imports.
- Web UI, HTTPS startup, client acceptance and application listing were observed on real Windows 7.
- The display failure originated in `QueryDisplayConfig`/DXGI discovery, followed by rejection of the YUV444 `SV_ViewportArrayIndex` shader. Both paths are avoided in the Win7 profile.
- GDI capture and encoder startup are confirmed working on real Windows 7, including complete Explorer icon movement updates. Native-format WASAPI system audio is confirmed working on the Moonlight client.
- Missing ViGEmBus is now non-fatal and disables only virtual gamepad support.

## Final Win7 build policy (2026-07-28)

The Win7 target no longer compiles the SudoVDA implementation or any virtual-audio driver. Link compatibility is preserved with a small virtual-display stub that only returns unavailable; no driver protocol or WDK headers are used by that object. Audio uses standard Windows 7 WASAPI loopback from an active playback endpoint.

HDR is forced off at RTSP negotiation, encoder capability reporting, and probing. GDI capture now reuses capture resources, limits pacing to one frame interval instead of accepting the former 200 ms stall, draws one cursor explicitly, and avoids the Win7 Mouse Keys workaround associated with host cursor flashing. Software H.264 uses a bounded CPU-based thread/slice count. These are code-path improvements, not a measured performance claim; FPS and cursor stability remain subject to testing on the user’s Windows 7 host.

The Web UI contains PIN pairing but no OTP controls, no online release/version check, no virtual-display or HDR controls, and defaults to the dark theme. Backend pairing behavior was intentionally left unchanged.


## Confirmed real-Win7 status (2026-07-28)

The user confirms that the optimized complete-frame GDI capture, Explorer tray
icon, and native-format WASAPI client audio work on the real Windows 7 host.
These items are marked PASS. The audio path implements Microsoft's
pre-Windows-10-1703 silent render-stream clock, retains timer polling as a
fallback, and converts the endpoint's native sample rate to Moonlight's 48 kHz.
See `audio-capture-windows7.md`.

## Stable release confirmation (2026-07-28)

The user reports that the final `54298570` build works stably with both the
previously repaired video/tray paths and the new system-audio path. Docker build,
checksums, and recursive PE audit also pass. This confirms the core physical-display
Moonlight streaming workflow on the tested Windows 7 SP1 x64 host. It does not
make SudoVDA, HDR, AV1, or untested hardware/driver combinations supported.

## Intermittent session failure follow-up (2026-07-28)

After the initial stable acceptance, the user reported one frozen-frame incident
followed by `STATUS_FATAL_APP_EXIT (0x40000015)`. Control/input remained alive
briefly, which is consistent with one media worker failing before process-level
`std::terminate`. The follow-up build validates audio resampler bounds and contains
audio capture, Opus encoder, and video worker exceptions. A contained fault is
written to the server log and ends only that session; the Apollo host remains
running. This follow-up binary requires real-Win7 confirmation before it is marked
stable.
