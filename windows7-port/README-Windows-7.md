# Apollo portable for Windows 7 SP1 x64 (unofficial)

This build is an unofficial compatibility port, not official Apollo support.
It requires a physical display. SudoVDA, Windows Graphics Capture, HDR and AV1
are unavailable. The optimized GDI capture backend reuses a persistent DIB and
paces at the requested frame interval, but it remains a software capture path.

## Audio without a bundled driver

Apollo uses Windows 7 WASAPI loopback with the documented silent render-clock
workaround and does not need its own driver when an active physical playback
endpoint exists. Connect/enable speakers, headphones,
HDMI audio, or another trusted Windows 7-compatible render endpoint. Run
`tools\audio-info.exe` to list device IDs. Normally leave `audio_sink` and
`virtual_sink` empty so Apollo captures the default playback endpoint; otherwise
put the selected device ID in `audio_sink`. If Windows reports no active render
endpoint, system-audio loopback is unavailable and Apollo continues without audio.
No virtual audio/display driver is bundled or compiled by this Win7 profile.

Do not install an Extended Kernel. Install only official Microsoft prerequisites
needed by your hardware drivers and SHA-2 servicing state. Windows 7 SP1 must also
provide Microsoft D3DCompiler_47 (for example through the official Microsoft
update); the Wine implementation is intentionally not bundled. HTTPS certificate
verification remains enabled. Start `sunshine.exe` from this directory; service
scripts are under `scripts/`.
