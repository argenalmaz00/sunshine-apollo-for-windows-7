# Disabled or unavailable features in the Windows 7 profile

| Feature | Scope | Reason | Fallback |
| - | - | - | - |
| Windows Graphics Capture | Win7 only | OS API does not exist | GDI BitBlt software capture |
| DXGI Desktop Duplication | Runtime unavailable on Win7 | Introduced in Windows 8 | GDI BitBlt software capture |
| SudoVDA automatic installation | Win7 only | Driver uses IddCx and UMDF 2.25 | Existing physical display or separately sourced Win7-compatible display driver |
| HDR capture/streaming | Win7 GDI path | No WGC/DXGI HDR capture and no Win7 HDR desktop pipeline | SDR |
| AV1 hardware path | Win7 profile | Driver/SDK/OS support cannot be guaranteed | H.264; HEVC only if PE-clean backend and driver validate |
| Windows Synthetic Pointer touch/pen | Win7 only | Synthetic pointer API is Windows 10 1809+ | `auto` selects Virtual HID when a compatible device exists, otherwise single-contact SendInput mouse emulation; explicit `synthetic_pointer` disables touch without terminating Apollo |

| YUV444 planar viewport shader | Win7 only | D3D compiler rejects the `SV_ViewportArrayIndex` vertex output used by this path | H.264 SDR-compatible shader paths remain enabled |
| Virtual gamepad when ViGEmBus is absent | Affected installation only | No usable ViGEmBus device is installed | Gamepad is disabled non-fatally; keyboard, mouse and touch fallback remain available |

## 2026-07-28 build policy

| Feature | State in Win7 build | Runtime behavior |
| - | - | - |
| SudoVDA virtual display | Not compiled or bundled | A small dependency-free stub reports unavailable; Apollo uses a physical display |
| Virtual audio driver | Not compiled or bundled | WASAPI loopback captures an active physical/trusted render endpoint; otherwise streaming continues without audio |
| HDR | Hard-disabled | Client HDR requests are forced to SDR; HDR probing and encoder capability advertisement are skipped |
| OTP pairing UI | Hidden in Web UI only | PIN pairing remains; backend pairing code and API routes are unchanged |
| Online version check | Disabled in Web UI | No GitHub release/version request is issued |
