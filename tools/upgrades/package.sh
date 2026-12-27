#!/usr/bin/env bash
set -euo pipefail
d="$WIN/upgrades"
app="$d/bin/appdata/native"
mkdir -p "$app/mods/b3wt-hud" "$d/LICENSES"
cp "$OUT"/{native_play.exe,Burnout3Launcher.exe,b3render.dll,SDL3.dll,b3-icon.png,b3modtool.exe} "$d/bin/"
cp -r tools/upgrades/hud/. "$app/mods/b3wt-hud/"
printf '[order]\nb3wt-hud = on\n' > "$app/mods.ini"
cp "$WIN/hdr-test/LICENSES/"* "$d/LICENSES/"
cp LICENSE "$d/LICENSES/port.txt"
cp tools/release/THIRD-PARTY-NOTICES.txt "$d/LICENSES/"
sed 's/$/\r/' tools/upgrades/Play.cmd > "$d/Play.cmd"
printf '%s\n' '// Player driving gravity -10 and Road Rage 120 seconds' 'patch=1,EE,004C9CC4,word,C1200000' 'patch=1,EE,0064E740,word,42F00000' > "$d/bin/WorldTour.pnach.example"
cp tools/upgrades/README.md "$d/README.txt"
printf '%s\n' "$GITHUB_SHA" > "$d/COMMIT.txt"
test -s "$app/mods/b3wt-hud/scripts/main.lua"
(cd "$d" && sha256sum Play.cmd bin/*.exe bin/*.dll bin/appdata/native/mods/b3wt-hud/scripts/main.lua > SHA256SUMS.txt)
