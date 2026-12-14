#!/bin/bash
# Laptop (Git Bash): builds GMCamera.dll on the Windows PC (C:\gmx\gmcamera) and brings it back.
set -eu
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; E='source/GMCamera_gml/extensions/GMCamera'; X="$E/source"
cd "$ROOT"
tar cf - tools/windows $X/src $X/include $X/code_gen $X/cmake $X/third_party $X/CMakeLists.txt $X/CMakePresets.json $(ls $X/CMakeUserPresets.json 2>/dev/null) | \
  ssh -o BatchMode=yes windowspc 'cmd /c "(if not exist C:\gmx\gmcamera mkdir C:\gmx\gmcamera) & cd /d C:\gmx\gmcamera & tar xf -"' 2>&1 | grep -v '^\*\*' || true
ssh -o BatchMode=yes windowspc 'powershell -NoProfile -ExecutionPolicy Bypass -File C:\gmx\gmcamera\tools\windows\build.ps1' 2>&1 | grep -v '^\*\*'
scp -q -o BatchMode=yes "windowspc:C:/gmx/gmcamera/$E/GMCamera.dll" $E/GMCamera.dll && ls -la $E/*.dll
