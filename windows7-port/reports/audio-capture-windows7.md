# Windows 7 audio-capture audit

## Verified source path

Apollo captures the system mix in `src/platform/windows/audio.cpp`, passes interleaved
48 kHz float samples to `src/audio.cpp`, encodes them with Opus, and sends the encoded
packets through the existing RTP audio channel. The encoder and RTP path contain no
Windows-version-specific audio APIs. The Win7 compatibility work is therefore isolated
to endpoint selection, WASAPI initialization, packet scheduling, and recovery.

## Win7-compatible paths

| Path | Windows 7 capability | Apollo disposition |
| - | - | - |
| WASAPI shared render-endpoint loopback (`IMMDevice`, `IAudioClient`, `IAudioCaptureClient`) | Native since Vista; captures the audio-engine system mix | Primary implementation |
| Silent event-driven render clock (`IAudioRenderClient`) | Microsoft's documented workaround for pre-Windows 10 1703 loopback clients | Implemented; wakes the Win7 capture reader without producing audible output |
| Timer-polled WASAPI loopback | Works without capture events | Retained as fallback if the render clock cannot initialize |
| Explicit active render endpoint | Native `IMMDeviceEnumerator::GetDevice` | Implemented for configured endpoint IDs |
| Default render endpoint | Native `GetDefaultAudioEndpoint(eRender, eConsole)` | Primary selection; first active render endpoint is the recovery path |
| Hardware loopback / “Stereo Mix” | Optional and driver-specific | Not required and not selected automatically; may be enabled by the user, but it is not a universal replacement |
| `waveIn*` / DirectSound Capture | Win7-compatible capture-device APIs, but they record an input endpoint, not the general render mix | Rejected as an automatic system-audio fallback; would capture a microphone unless the driver exposes Stereo Mix |
| Media Foundation audio capture | Available on Win7, but does not provide a separate universal system-loopback source | No benefit over WASAPI for this task |
| Vendor/virtual audio endpoint | Depends on an installed signed driver | Supported as an ordinary active render endpoint; no driver is bundled |

## APIs deliberately not used on Win7

| Newer mechanism | Reason |
| - | - |
| `IAudioClient2`, `IAudioClient3` | Windows 8/10 additions; unnecessary for endpoint loopback |
| `ActivateAudioInterfaceAsync` and process-loopback activation parameters | Modern app/process loopback path; unavailable on Windows 7 |
| AudioGraph / WinRT audio APIs | Not available on Windows 7 and would introduce WinRT/API-set dependencies |
| Capture-event signaling on the loopback client itself | Microsoft documents that this does not work before Windows 10 1703 |

## Failure handling and diagnostics

- Failure of the silent render clock falls back once to timer polling; Apollo continues.
- Endpoint removal returns `reinit` and uses the existing audio reinitialization loop.
- Missing Windows Audio service or an unusable endpoint disables only stream audio.
- After 32 packets Apollo logs whether non-silent packets were observed.
- After repeated empty polls Apollo logs that no WASAPI packets are being produced.
- No error is repeated on every audio move/packet.
- DRM-protected audio can be unavailable to loopback by Windows design.

## Evidence from the user's Win7 host

The supplied `audio-info.exe` screenshot shows one active stereo render endpoint,
`Динамики (Устройство с поддержкой High Definition Audio)`. It does not show a second
active virtual render endpoint. This is sufficient for standard WASAPI loopback, but
sound must actually be routed to that endpoint and the Windows Audio service must be
running. The screenshot confirms enumeration/activation only; it does not prove that
non-silent loopback packets were received.

## References

- Microsoft: https://learn.microsoft.com/en-us/windows/win32/coreaudio/loopback-recording
- Microsoft `IAudioClient::Initialize`: https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudioclient-initialize
- Microsoft device formats: https://learn.microsoft.com/en-us/windows/win32/coreaudio/device-formats
- Microsoft `IAudioClient::Start`: https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudioclient-start

## Current validation status

Compilation and PE-import validation completed successfully in Docker. The user
tested the exact native-format build on real Windows 7 SP1 x64 and confirmed that
non-silent system audio is received by the Moonlight client. System audio, tray
visibility, and complete GDI screen updates are **PASS on real Windows 7**.


## OBS Studio 27.2.4 source comparison

Official OBS tag `27.2.4` (`aab14ba29a759037e42610f127ba844f17dbd416`) was inspected because it is the final OBS 27 release used on Windows 7. Its `plugins/win-wasapi/win-wasapi.cpp` path does three relevant things:

1. Calls `IAudioClient::GetMixFormat()` and initializes loopback with that native format.
2. Explicitly polls every 10 ms because its source says Windows 7 does not wake for LOOPBACK.
3. Primes a silent render buffer to prevent the endpoint stream from stopping during silence.

Apollo already had timer polling and now has a stronger continuous silent render clock. The remaining difference was native-format capture. The Win7 profile now prefers the exact 32-bit-float native mix format and performs stateful interleaved linear sample-rate conversion inside Apollo when the endpoint is not 48 kHz. The Windows 10/11 capture path is unchanged.

OBS 27.2.4 also contains hotfix commit `b718aa41f47ae893dea89e569f6533190e4409bb`, which disables its RTWQ work-queue path before Windows 10 build 15063. Apollo does not use RTWQ, so no RTWQ code or dependency was imported.

Official source:

- https://github.com/obsproject/obs-studio/tree/27.2.4/plugins/win-wasapi
- https://github.com/obsproject/obs-studio/commit/b718aa41f47ae893dea89e569f6533190e4409bb
- https://obsproject.com/blog/obs-studio-27-release-notes

## Other open-source recorders/libraries checked

| Project | System-audio mechanism | Different usable Win7 mechanism? |
| - | - | - |
| NAudio `WasapiLoopbackCapture` | WASAPI loopback on a selected render endpoint | No; same Windows audio-engine source |
| ShareX | FFmpeg DirectShow input named `virtual-audio-capturer` | Requires a separately installed DirectShow filter |
| `virtual-audio-capture-grabber-device` used by ShareX | Native `GetMixFormat`, timer-polled WASAPI loopback, plus a continuous silent render thread | Same mechanism now implemented directly in Apollo; its DLL is not bundled |
| ScreenToGif current source | Current releases require modern .NET/Windows | Not a Win7 solution |

No recorder contained a second undocumented Win7 API that captures the system mix independently of the Windows audio engine. The viable driver-free Win7 solution is native-format WASAPI render-endpoint loopback with polling/silent-render keepalive. The other general solution is an external virtual/DirectShow audio driver, which is intentionally not bundled.
