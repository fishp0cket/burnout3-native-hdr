#!/usr/bin/env bash
# Produce a temporary renderer-only test kit for an existing installation.
set -euo pipefail
cd "$(dirname "$0")/../.."
dest="$WIN/hdr-test"
lic="$dest/LICENSES"
mkdir -p "$lic"
cp "$OUT/b3render.dll" "$dest/"
cp docs/windows-hdr.md "$dest/README.txt"
cp LICENSE "$lic/port.txt"
cp "$SDL3_MINGW/share/licenses/SDL3/LICENSE.txt" "$lic/SDL3-LICENSE.txt"
l="$WIN/toolchain/mingw64/share/licenses"
cp "$l/zlib/LICENSE" "$lic/zlib-LICENSE.txt"
cp "$l/crt/COPYING.MinGW-w64-runtime.txt" "$lic/mingw-w64-runtime-COPYING.txt"
cp "$l/winpthreads/COPYING" "$lic/winpthreads-COPYING.txt"
cp "$l/libstdc++/COPYING.RUNTIME" "$lic/GCC-RUNTIME-LIBRARY-EXCEPTION.txt"
for n in libchdr lzma miniz zstd; do cp "src/native/third_party/libchdr/LICENSE-$n.txt" "$lic/$n-LICENSE.txt"; done
for n in dr_libs minimp3 stb_vorbis; do cp "src/native/third_party/LICENSE-$n.txt" "$lic/$n-LICENSE.txt"; done
cp src/third_party/lua-5.4.9/LICENSE.txt "$lic/Lua-LICENSE.txt"
awk '/This software is available under 2 licenses/{on=1} on{print} /^\*\//{if(on) exit}' src/b3launcher/third_party/stb_truetype.h > "$lic/stb_truetype-LICENSE.txt"
test -s "$lic/stb_truetype-LICENSE.txt"
version=$(tr -d '\r\n ' < VERSION)
sed "s/@VERSION@/$version+$B3_VERSION_HASH/g; s/@SDL_VERSION@/3.4.2/g" tools/release/THIRD-PARTY-NOTICES.txt > "$lic/THIRD-PARTY-NOTICES.txt"
printf 'Windows x64 experimental HDR renderer for %s\r\nSource %s\r\n' "$version" "$GITHUB_SHA" > "$dest/VERSION.txt"
for name in Play-HDR Check-HDR; do
    check=0
    if [[ $name == Check-HDR ]]; then check=1; fi
    {
        echo '@echo off'
        echo 'setlocal'
        echo 'cd /d "%~dp0"'
        echo 'if not exist "%~dp0Burnout3Launcher.exe" goto missing'
        echo 'if not exist "%~dp0native_play.exe" goto missing'
        echo 'if not exist "%~dp0b3render.dll" goto missing'
        echo 'set "B3_HDR=1"'
        echo "set \"B3_HDR_CHECK=$check\""
        echo 'start "" "%~dp0Burnout3Launcher.exe"'
        echo 'exit /b 0'
        echo ':missing'
        echo 'echo Put this script and the test DLL beside Burnout3Launcher.exe and native_play.exe.'
        echo 'pause'
        echo 'exit /b 1'
    } | sed 's/$/\r/' > "$dest/$name.cmd"
done
(cd "$dest" && sha256sum b3render.dll Play-HDR.cmd Check-HDR.cmd > SHA256SUMS.txt)
