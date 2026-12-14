#!/bin/bash
# Laptop (Git Bash): builds libGMCamera.so (arm64-v8a, armeabi-v7a, x86_64) on the Windows PC and brings them back.
set -eu
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; E='source/GMCamera_gml/extensions/GMCamera'; X="$E/source"
cd "$ROOT"
tar cf - tools/windows $X/src $X/include $X/code_gen $X/cmake $X/third_party/CMakeLists.txt $X/third_party/zxing $X/CMakeLists.txt $X/CMakePresets.json | \
  ssh -o BatchMode=yes windowspc 'cmd /c "(if not exist C:\gmx\gmcamera mkdir C:\gmx\gmcamera) & cd /d C:\gmx\gmcamera & tar xf -"' 2>&1 | grep -v '^\*\*' || true
ssh -o BatchMode=yes windowspc 'powershell -NoProfile -ExecutionPolicy Bypass -File C:\gmx\gmcamera\tools\windows\build_android_libs.ps1 -Ndk C:\gmx\gmmic\27.2.12479018' 2>&1 | grep -v '^\*\*'
scp -q -r -o BatchMode=yes "windowspc:C:/gmx/gmcamera/$E/AndroidSource/libs" $E/AndroidSource/ && ls -la $E/AndroidSource/libs/*
