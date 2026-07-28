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

Compilation and PE-import validation can be completed in Docker. Actual non-silent
capture remains **NOT TESTED for the new binary** until it is streamed on the user's
real Windows 7 SP1 x64 host. Tray visibility and complete GDI screen updates are
**PASS on real Windows 7**, confirmed by the user.
