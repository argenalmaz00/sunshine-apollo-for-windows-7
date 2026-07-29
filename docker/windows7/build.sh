#!/usr/bin/env bash
set -euo pipefail
SRC=${SRC:-/src}; OUT=${OUT:-/release/windows7-x64}; MINGW=/opt/msys64/mingw64/bin
[[ "$OUT" == /release/windows7-x64 || "$OUT" == "$SRC/release/windows7-x64" ]] || { echo "Unsafe OUT" >&2; exit 2; }
rm -rf -- "$OUT"
rm -rf -- "$SRC/build-win7"
mkdir -p "$OUT/reports" "$OUT/licenses" "$OUT/config" "$OUT/scripts" "$SRC/build-win7"
cd "$SRC"

apply_submodule_patch() {
  local submodule=$1 patch_file=$2
  if git -c safe.directory="$submodule" -C "$submodule" apply --reverse --check "$patch_file" >/dev/null 2>&1; then
    return 0
  fi
  git -c safe.directory="$submodule" -C "$submodule" apply --check "$patch_file"
  git -c safe.directory="$submodule" -C "$submodule" apply "$patch_file"
}
apply_submodule_patch "$SRC/third-party/libdisplaydevice" "$SRC/windows7-port/patches/libdisplaydevice-windows7.patch"
apply_submodule_patch "$SRC/third-party/tray" "$SRC/windows7-port/patches/tray-windows7.patch"
npm install --ignore-scripts --no-package-lock --no-audit --no-fund
SUNSHINE_SOURCE_ASSETS_DIR="$SRC/src_assets" SUNSHINE_ASSETS_DIR="$SRC/build-win7" npm run build
mkdir -p "$SRC/build-win7/_deps/boost-src"
curl -fsSL https://github.com/boostorg/boost/releases/download/boost-1.89.0/boost-1.89.0-cmake.tar.xz -o /tmp/boost-1.89.0.tar.xz
echo "67acec02d0d118b5de9eb441f5fb707b3a1cdd884be00ca24b9a73c995511f74  /tmp/boost-1.89.0.tar.xz" | sha256sum -c -
tar -xJf /tmp/boost-1.89.0.tar.xz -C "$SRC/build-win7/_deps/boost-src" --strip-components=1
rm /tmp/boost-1.89.0.tar.xz
wsrc=$(winepath -w "$SRC"); wbuild=$(winepath -w "$SRC/build-win7"); wout=$(winepath -w "$OUT"); wgcc=$(winepath -w "$MINGW/gcc.exe"); wboost=$(winepath -w "$SRC/build-win7/_deps/boost-src")
wgcc=Z:/opt/msys64/mingw64/bin/gcc.exe
export WINEPATH="$(winepath -w "$MINGW")"
wine "$MINGW/cmake.exe" -S "$wsrc" -B "$wbuild" -G Ninja -DAPOLLO_WINDOWS7_PORT=ON -DAPOLLO_PREBUILT_WEB_UI=ON -DFETCHCONTENT_SOURCE_DIR_BOOST="$wboost" -DSUNSHINE_ENABLE_TRAY=ON -DBUILD_TESTS=OFF -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS_RELEASE="-O1 -DNDEBUG" -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG" -DCMAKE_C_COMPILER="$MINGW/gcc.exe" -DCMAKE_CXX_COMPILER="$MINGW/g++.exe" -DCMAKE_RC_COMPILER="$MINGW/windres.exe" -DCMAKE_RC_FLAGS= -DPKG_CONFIG_EXECUTABLE="$MINGW/pkgconf.exe"
wine cmd.exe /d /s /c "set PATH=Z:\opt\msys64\mingw64\bin;%PATH%&& Z:\opt\msys64\mingw64\bin\cmake.exe --build $wbuild --parallel ${APOLLO_BUILD_JOBS:-$(nproc)}"
[[ -f "$SRC/build-win7/sunshine.exe" ]] || { echo "Native build incomplete: sunshine.exe is missing" >&2; exit 3; }
wine "$MINGW/cmake.exe" --install "$wbuild" --prefix "$wout"
cp "$OUT/sunshine.exe" "$OUT/Apollo.exe"
cp LICENSE "$OUT/LICENSE"; cp docs/legal.md "$OUT/licenses/third-party.md"
cp windows7-port/reports/*.md "$OUT/reports/"; cp windows7-port/README-Windows-7.md windows7-port/CHANGELOG-Windows-7.md "$OUT/"
python3 docker/windows7/pe_audit.py "$OUT"
{
 echo repository=https://github.com/ClassicOldSong/Apollo.git; echo branch=$(git -c safe.directory="$SRC" branch --show-current); echo commit=$(git -c safe.directory="$SRC" rev-parse HEAD); echo commit_date=$(git -c safe.directory="$SRC" show -s --format=%cI HEAD); echo source_version=$(git -c safe.directory="$SRC" describe --tags --always); echo build_utc=$(date -u +%FT%TZ)
 find /opt/msys64/var/lib/pacman/local -mindepth 1 -maxdepth 1 -type d -printf '%f\n' 2>/dev/null || true
} > "$OUT/reports/build-info.txt"
(cd "$OUT" && find . -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS)

mkdir -p /release/packages/reports
makensis \
  -DRELEASE_DIR="$OUT" \
  -DOUTPUT_FILE="/release/packages/Apollo-Windows7-x64-Setup.exe" \
  -DPORT_VERSION="$(date -u +%Y.%m.%d)" \
  "$SRC/installer/windows7/Apollo-Windows7.nsi"
python3 "$SRC/docker/windows7/pe_audit.py" /release/packages
sha256sum /release/packages/Apollo-Windows7-x64-Setup.exe \
  > /release/packages/Apollo-Windows7-x64-Setup.exe.sha256
