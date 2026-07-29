# Portable Windows 7 package

`Apollo-Windows7-x64-crash-hardened-47d85521.zip` is the complete unofficial
portable build for Windows 7 SP1 x64.

- Source commit: `47d85521db971040d66ac1f3e077c5ab78a9e57f`
- Apollo.exe SHA-256:
  `8a4244d0b016b9a1c8d58f5c9a6f9dd91c7f1121ecff4f7b3dbcff87ce371603`
- ZIP SHA-256:
  `269af6bdfe968c936d0d791bb6a0bb062ae58ca043ee9d649b941beaae9f7b86`
- PE audit: 6 files checked, 0 unsupported imports

Extract the complete `windows7-x64` directory. Do not copy only `Apollo.exe`;
the accompanying assets, tools, reports, and runtime DLL are part of the
portable release.

This build contains media-worker exception containment: an audio/video worker
failure is logged on the host, only the affected session is terminated, and the
Apollo server remains available for reconnection. This follow-up hardening
requires confirmation on a real Windows 7 host.
