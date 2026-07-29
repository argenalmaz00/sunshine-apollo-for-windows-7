# Windows 7 installer

The NSIS installer embeds the already packaged and PE-audited
`release/windows7-x64` directory. It installs the existing `ApolloService`,
adds program-scoped TCP/UDP firewall rules, enables automatic service startup,
and creates Start Menu shortcuts.

No driver is bundled or installed. In particular, the Windows 10+ SudoVDA
driver, a virtual audio driver, and ViGEmBus 1.21 are excluded.

The installer is built automatically by `docker/windows7/build.sh`. To build it
manually on Debian with NSIS installed:

```bash
makensis \
  -DRELEASE_DIR="$PWD/release/windows7-x64" \
  -DOUTPUT_FILE="$PWD/release-packages/Apollo-Windows7-x64-Setup.exe" \
  installer/windows7/Apollo-Windows7.nsi
```

The resulting installer is unsigned. Verify its SHA-256 checksum before use.
