#!/bin/bash
# On the Mac: builds the GMCamera demo as an iOS app, for the simulator and for a device, without signing. It checks
# that everything links and what ends up in the app; it runs nothing (GameMaker 2024.14's runner can't start on the iOS
# 27 simulator, and that has no camera anyway).   bash tools/mac/build_ios_app.sh [work folder]
set -u
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
WORK="${1:-/tmp/gmcamera_ios_app}"
export PATH="$HOME/tools/bin:$PATH"
RT=$(ls -d /Users/Shared/GameMakerStudio2/Cache/runtimes/runtime-* | sort -V | tail -1)
IGOR="$RT/bin/igor/osx/arm64/Igor"
UF=$(dirname "$(ls -t "$HOME/Library/Application Support/GameMakerStudio2"/*/licence.plist | head -1)")
OUT="$WORK/out"
rm -rf "$WORK"; mkdir -p "$WORK/proj" "$OUT"
echo "== igor ($(basename "$RT"))"
tar cf - -C "$ROOT/source/GMCamera_gml" --exclude=extensions/GMCamera/source . | tar xf - -C "$WORK/proj"
(cd "$WORK" && "$IGOR" -j=8 "--project=$WORK/proj/GMCamera.yyp" --config=Autotest "--rp=$RT" "--uf=$UF" \
    "--cache=$WORK/cache" "--temp=$WORK/temp" "--of=$WORK/bin/game.ios" "--tf=$WORK/bin/GMCamera.ipa" -r=VM -- ios Package \
    > "$OUT/igor.log" 2>&1)
XP="$WORK/bin/GMCamera"
[ -d "$XP/GMCamera.xcodeproj" ] || { echo "IGOR MADE NO XCODE PROJECT"; grep -iE "error" "$OUT/igor.log" | head -20; tail -5 "$OUT/igor.log"; exit 1; }
# Igor leaves Fw/ empty when it runs on the Mac itself (the IDE unzips the framework when it builds remotely)
unzip -q -o "$WORK/proj/extensions/GMCamera/iOSSourceFromMac/GMCamera.zip" -d "$XP/Fw"
for SDK in iphonesimulator iphoneos; do
    echo "== xcodebuild $SDK (no signing)"
    DEST="generic/platform=iOS"; [ $SDK = iphonesimulator ] && DEST="generic/platform=iOS Simulator"
    (cd "$XP" && xcodebuild -project GMCamera.xcodeproj -scheme GMCamera -configuration Release -sdk $SDK -destination "$DEST" \
        -derivedDataPath "$WORK/dd" CODE_SIGNING_ALLOWED=NO IPHONEOS_DEPLOYMENT_TARGET=15.0 build > "$OUT/$SDK.log" 2>&1)
    APP="$WORK/dd/Build/Products/Release-$SDK/GMCamera.app"
    if ! grep -q "BUILD SUCCEEDED" "$OUT/$SDK.log"; then
        echo "FAILED"; grep -E "error:|Undefined symbols|referenced from" "$OUT/$SDK.log" | sort -u | head -30; continue
    fi
    BINARY="$APP/$(/usr/libexec/PlistBuddy -c 'Print CFBundleExecutable' "$APP/Info.plist")"
    echo "ok: $(lipo -archs "$BINARY"), camera text: $(/usr/libexec/PlistBuddy -c 'Print NSCameraUsageDescription' "$APP/Info.plist")"
    SYMBOLS="$(nm "$BINARY" 2>/dev/null)"
    echo "GMCamera functions linked in: $(grep -c ' ___EXT_NATIVE__.*device_camera' <<< "$SYMBOLS")"
    # dlsym finds only what is in the export table
    xcrun dyld_info -exports "$BINARY" | grep -q gmcamera_get_frame_api && echo "frame hand-off symbol: exported" || echo "frame hand-off symbol: MISSING"
done
