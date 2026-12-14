#!/bin/bash
# Laptop (Git Bash): builds the macOS library (arm64 + x86_64) on the Mac mini and brings libGMCamera.dylib back.
#     bash tools/mac/build_mac.sh
set -eu
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; E='source/GMCamera_gml/extensions/GMCamera'; X="$E/source"
cd "$ROOT"
tar czf - $X/src $X/include $X/code_gen $X/cmake $X/third_party $X/CMakeLists.txt $X/CMakePresets.json $(ls $X/CMakeUserPresets.json 2>/dev/null) | \
  ssh -o BatchMode=yes macmini "mkdir -p ~/Github/GMCamera && cd ~/Github/GMCamera && rm -rf $X/src $X/third_party && tar xzf - 2>/dev/null; cd $X && export PATH=\$HOME/tools/bin:\$PATH && \
  (cmake --preset macos-release > /tmp/gmcamera_cfg.log 2>&1 || (tail -30 /tmp/gmcamera_cfg.log; exit 1)) && cmake --build --preset macos-release -- -k 0 2>&1 | grep -E 'error|warning: |FAILED|undefined|referenced|Linking CXX shared' | head -60; ls -la ../*.dylib; lipo -archs ../libGMCamera.dylib; otool -L ../libGMCamera.dylib | head -30; nm -gU ../libGMCamera.dylib | grep -v ' ___EXT_NATIVE' | head"
scp -q -o BatchMode=yes macmini:Github/GMCamera/$E/libGMCamera.dylib $E/libGMCamera.dylib && ls -la $E/*.dylib
