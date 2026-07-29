# Apollo for Windows 7 SP1 x64 — stable unofficial port

This repository contains an unofficial compatibility port of the official
[ClassicOldSong/Apollo](https://github.com/ClassicOldSong/Apollo) project. It
does not claim or imply official Windows 7 support.

## Stable release

- Upstream base: `adc5c5a0bd80831ce495434bb16aee2cd4175fb8`
- Last user-accepted Win7 source commit:
  `54298570aad3b489054468deb2b298f54b4aaa42`
- Latest crash-hardened source commit:
  `47d85521db971040d66ac1f3e077c5ab78a9e57f`
- Latest source version: `v0.4.8-32-g47d85521`
- Target: Windows 7 SP1 x64
- Runtime: native Windows 7 APIs; no Extended Kernel or system-DLL replacement
- Portable executable: `release/windows7-x64/Apollo.exe`
- Apollo.exe SHA-256:
  `8a4244d0b016b9a1c8d58f5c9a6f9dd91c7f1121ecff4f7b3dbcff87ce371603`
- Portable ZIP SHA-256:
  `269af6bdfe968c936d0d791bb6a0bb062ae58ca043ee9d649b941beaae9f7b86`

The user tested the `54298570` build on real Windows 7 SP1 x64 and confirmed
video streaming, complete screen updates, cursor, tray icon, and system audio on
the Moonlight client. The later `47d85521` build contains the same functionality
plus media-worker exception containment and audio-resampler bounds validation.
It passed compilation, packaging, checksums, and PE audit; real Windows 7
retesting of the crash-hardening change is still required.

## Confirmed functionality

| Function | Status on real Windows 7 | Notes |
| - | - | - |
| Native process startup | PASS | No missing-entry-point loader errors |
| HTTPS Web UI | PASS | Certificate verification remains enabled |
| PIN pairing | PASS | Pairing crash fixed and regression-tested |
| Application list and launch | PASS | Win7-compatible process/job path |
| Keyboard and mouse | PASS | Existing Apollo input path retained |
| Touch and pen | PARTIAL | Single-contact mouse fallback; optional external Virtual HID adapter |
| Physical display capture | PASS | Persistent full-frame GDI BitBlt backend |
| Cursor and Explorer composition | PASS | Cursor overlay and `CAPTUREBLT`/DWM synchronization |
| H.264 software streaming | PASS | Confirmed stable by the user |
| System audio on client | PASS | Native-format WASAPI loopback, 10 ms polling, silent render clock, 48 kHz conversion |
| Tray icon | PASS | Works for the interactive Apollo process |
| Display reconnect | PARTIAL | Implemented; topology/lock scenarios not exhaustively tested |
| Virtual gamepad | OPTIONAL | Requires a compatible installed ViGEmBus |
| Built-in SudoVDA virtual display | NOT SUPPORTED | IddCx/UMDF driver architecture is unavailable on Windows 7 |
| HDR / AV1 | NOT SUPPORTED | Explicitly disabled in the Win7 profile |

## Main replacements relative to upstream Apollo

| Original Apollo technology/API | Windows 7 implementation | Difference |
| - | - | - |
| Windows Graphics Capture | GDI `BitBlt` full-frame capture | Software/system-memory capture; no WGC |
| DXGI Desktop Duplication | Physical-display GDI backend | No GPU zero-copy capture |
| DXGI/DisplayConfig-only discovery | `EnumDisplayDevicesW`, `EnumDisplaySettingsExW`, `CreateDCW` | Physical displays only |
| `GetDpiForSystem` | Dynamic lookup, then `GetDeviceCaps(LOGPIXELSX)` | Legacy system DPI fallback |
| `GetHostNameW` | `gethostname` plus UTF-16/UTF-8 conversion | Same host-discovery purpose |
| `SetDefaultDllDirectories` | Dynamic lookup, then `SetDllDirectoryW(L"")` | Less granular legacy DLL-search hardening |
| `WaitOnAddress` through Boost | Generic Boost wait backend | Possible unmeasured synchronization overhead |
| Synthetic Pointer touch APIs | Dynamic lookup; Virtual HID adapter; `SendInput` mouse fallback | Mouse mode supports one contact |
| Modern process attribute list | `CreateProcessW`, Job Object assignment, `ResumeThread` | Job assignment occurs after creation |
| Event-driven modern loopback | Win7 WASAPI polling plus silent render clock | Driver-free Win7 system-mix capture |
| Forced 48 kHz endpoint format | Native `GetMixFormat()` plus Apollo resampling to 48 kHz | Linear conversion for non-48-kHz devices |
| SudoVDA/IddCx virtual display | Safe unavailable stub and physical monitor | Built-in virtual display is absent |
| HDR negotiation | Forced SDR | HDR is unavailable |

The complete per-function table is in
[`windows7-port/reports/replaced-functions.md`](windows7-port/reports/replaced-functions.md).
Disabled features are documented in
[`windows7-port/reports/disabled-features.md`](windows7-port/reports/disabled-features.md).

## Building

```bash
docker build -f docker/windows7/Dockerfile -t apollo-win7-builder .
docker run --rm \
  -v "$PWD:/src" \
  -v "$PWD/release:/release" \
  -e APOLLO_BUILD_JOBS="$(nproc)" \
  apollo-win7-builder
```

The build creates `release/windows7-x64/`, checks every packaged PE file, fails
on unsupported Windows imports, and generates `SHA256SUMS`.

## Installation

1. Copy the complete `release/windows7-x64/` directory to Windows 7.
2. Stop and remove any older Apollo instance before replacing its files.
3. Run `Apollo.exe` interactively, or install the service with the supplied scripts.
4. Keep an active physical playback endpoint enabled for system-audio loopback.
5. Open the local HTTPS Web UI and pair the Moonlight/Artemis client.

No virtual display or virtual audio driver is bundled. Standard system audio is
captured from the active Windows render endpoint and transmitted to the client.

## Validation

- Docker/MinGW-w64 configure and native link: PASS
- Web UI production build: PASS
- Touch backend CTest: PASS
- Pairing regression tests: PASS, 9/9
- Recursive PE audit: PASS, 6 files, 0 unsupported imports
- SHA-256 verification of the portable directory: PASS
- Real Windows 7 SP1 x64 video, cursor, tray, pairing and client audio:
  PASS on `54298570`; crash-hardening build `47d85521` requires retest

More detail:

- [`compatibility-report.md`](windows7-port/reports/compatibility-report.md)
- [`test-results.md`](windows7-port/reports/test-results.md)
- [`audio-capture-windows7.md`](windows7-port/reports/audio-capture-windows7.md)
- [`CHANGELOG-Windows-7.md`](windows7-port/CHANGELOG-Windows-7.md)
