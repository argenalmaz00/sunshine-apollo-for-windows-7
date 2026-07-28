# Apollo unofficial Windows 7 x64 build

This profile builds the official ClassicOldSong/Apollo source with the isolated
`APOLLO_WINDOWS7_PORT` compatibility profile. It uses the MSVCRT MinGW64
environment, not UCRT64. SudoVDA and Windows Graphics Capture are intentionally
excluded because their required OS facilities do not exist on Windows 7.

```bash
docker build -f docker/windows7/Dockerfile -t apollo-win7-builder .
docker run --rm -v "$PWD:/src" -v "$PWD/release:/release" apollo-win7-builder
```

The build fails when the PE auditor finds a forbidden API, API-set DLL, debug
runtime, UCRT dependency, or unresolved non-system DLL.
