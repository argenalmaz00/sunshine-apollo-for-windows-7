# Windows 7 port changes

## Session crash containment — 2026-07-28

- Added bounds validation to the Win7 native-rate audio resampler, including
  high-rate endpoints where consumed frames can exceed interpolation lookahead.
- Contained audio capture, Opus encoder, and video worker exceptions at their
  thread boundaries so they cannot invoke `std::terminate()` for the process.
- On a contained worker failure, Apollo logs the server-side reason, terminates
  only the affected streaming session, and remains available for reconnection.

## Stable release — 2026-07-28

- Marked the `54298570` native-format audio build stable after the user confirmed
  video, complete screen updates, cursor, tray, pairing, application launch, and
  system audio on a real Windows 7 SP1 x64 host.
- Docker build, portable checksums, and recursive PE import audit pass.
- Added a root stable-release guide and consolidated the original-versus-Win7
  replacement table and known limitations.

- Added isolated `APOLLO_WINDOWS7_PORT` CMake profile.
- Added centralized Win7 API compatibility helpers.
- Added GDI BitBlt system-memory capture fallback.
- Removed direct WindowsApp/WGC linkage from the Win7 profile.
- Excluded incompatible SudoVDA payload and automatic installation.
- Added fail-closed recursive PE import/dependency audit.

- Reworked Win7 physical-display discovery to avoid failing `QueryDisplayConfig` and DXGI output requirements.
- Disabled only the incompatible YUV444 `SV_ViewportArrayIndex` shader in the Win7 profile.
- Stopped probing the incompatible SudoVDA device on Win7.
- Added Win7-compatible command process creation and post-create Job Object assignment.
- Made missing ViGEmBus a non-fatal gamepad-only limitation.

- Fixed a use-after-free/double erase in the successful PIN pairing path; updated pairing tests pass 9/9.

- Fixed the first-frame GDI crash caused by dereferencing an uninitialized DXGI factory.
- Added a GDI first-frame log marker and corrected array buffer deallocation.
- Limited Win7 GDI encoder probing to libx264 software encoding to remove failed hardware probes and RTSP delay.

## 2026-07-28 cursor/performance cleanup

- Removed bundled virtual-audio material and excluded the real SudoVDA implementation from the Win7 target; only a dependency-free safe stub is linked.
- Reworked GDI capture to reuse its DC and top-down DIB, fixed frame pacing that could fall to about 5 FPS, and draws one cursor overlay without CAPTUREBLT duplication.
- Disabled the Windows 7 Mouse Keys workaround that could make the host cursor flash in service sessions.
- Increased libx264 worker threads/slices from the previous two-thread floor to a bounded CPU-based value.
- Hard-disabled HDR negotiation, probing, and advertised encoder capability in the Win7 profile.
- Removed OTP, virtual-display and HDR controls from the Web UI, removed online version checks, and made dark mode the default. Pairing backend endpoints remain unchanged.
- Documented physical-endpoint WASAPI loopback; no virtual audio driver is compiled or bundled.

## 2026-07-28 audio/composition/tray fixes

- Replaced unsupported pre-Windows-10 event-driven WASAPI loopback with timer-driven packet polling in the Win7 profile.
- Corrected WASAPI `REFERENCE_TIME` conversion from 100 ns units to milliseconds.
- Added direct capture of a selected render endpoint and fallback to the active default endpoint when Win7 PolicyConfig cannot route audio.
- Restored `CAPTUREBLT` with a DWM flush so Explorer drag images, layered windows and menus are captured as part of each complete frame.
- Forced `SUNSHINE_TRAY=1` when tray support is requested and fixed Win7 `NIM_ADD` ordering by loading a valid icon before registration.

## 2026-07-28 Win7 audio render-clock fix

- Added Microsoft's documented pre-Windows-10-1703 loopback scheduling workaround: an event-driven silent render stream wakes the WASAPI loopback reader.
- Retained timer polling if the render clock cannot initialize.
- Added one-shot diagnostics for no packets, all-silent packets, and non-silent packets.
- Marked complete-frame GDI capture and tray visibility PASS after user confirmation on real Windows 7.

## 2026-07-28 OBS 27.2.4 native-format audio path

- Audited official OBS Studio 27.2.4 `win-wasapi`, including its Windows 7 10 ms polling path and silent render priming.
- Changed Win7 loopback to prefer the endpoint's exact 32-bit-float `GetMixFormat()` instead of requiring the old Windows audio engine to convert directly to 48 kHz.
- Added internal stateful sample-rate conversion to Moonlight's required 48 kHz.
- Audited NAudio, ShareX, and `virtual-audio-capture-grabber-device`; all driver-free approaches reduce to WASAPI loopback, while ShareX's alternative requires an external DirectShow filter.
