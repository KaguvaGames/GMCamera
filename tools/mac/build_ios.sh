#!/bin/bash
# Laptop (Git Bash): builds the iOS xcframework on the Mac mini and brings iOSSourceFromMac/GMCamera.zip back.
set -eu
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; E='source/GMCamera_gml/extensions/GMCamera'; X="$E/source"
cd "$ROOT"
tar czf - $X/src $X/include $X/code_gen $X/cmake $X/third_party/CMakeLists.txt $X/third_party/zxing $X/CMakeLists.txt $X/CMakePresets.json $X/CMakeUserPresets.json | \
  ssh -o BatchMode=yes macmini "mkdir -p ~/Github/GMCamera && cd ~/Github/GMCamera && rm -rf $X/src && tar xzf - 2>/dev/null; cd $X && export PATH=\$HOME/tools/bin:\$PATH && \
  (cmake --preset ios-xcframework-native-release > /tmp/gmcamera_ios_cfg.log 2>&1 || (tail -30 /tmp/gmcamera_ios_cfg.log; exit 1)) && cmake --build --preset gmcamera-ios-xcframework-native-release > /tmp/gmcamera_ios.log 2>&1; grep -E 'error:|warning: .*(backend_ios|deprecated)|FAILED|Undefined|BUILD' /tmp/gmcamera_ios.log | sort -u | head -40; ls -la ../iOSSourceFromMac"
mkdir -p $E/iOSSourceFromMac; scp -q -o BatchMode=yes macmini:Github/GMCamera/$E/iOSSourceFromMac/GMCamera.zip $E/iOSSourceFromMac/ && unzip -l $E/iOSSourceFromMac/GMCamera.zip
