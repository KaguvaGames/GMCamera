#!/bin/bash
# The part of build_linux.sh that runs on the VM
cd ~/Github/GMCamera/source/GMCamera_gml/extensions/GMCamera/source || exit 1
L=~/Github/GMCamera/linux_build.log
# GCC: 22.04's clang 14 can't compile the C++20 ranges of its own standard library, which ZXing uses
grep -qs 'CXX_COMPILER:.*g++$' out/build/linux-clang-x64-release/CMakeCache.txt && ! grep -qs 'CXX_COMPILER:.*clang' out/build/linux-clang-x64-release/CMakeCache.txt || rm -rf out
jammy cmake --preset linux-clang-x64-release -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ </dev/null > $L 2>&1 || { echo "CONFIGURE FAILED"; tail -30 $L; exit 1; }
grep -E "SDL_(PIPEWIRE|LIBUDEV|DBUS|CAMERA)|[Pp]ipewire|v4l|V4L" $L | head
jammy cmake --build --preset linux-clang-x64-release -j4 </dev/null >> $L 2>&1 || { echo "BUILD FAILED"; grep -E "error|FAILED" $L | head -40; exit 1; }
grep -E "warning:" $L | grep -v third_party | sort -u | head
cd ..; ls -la libGMCamera.so && strip --strip-unneeded libGMCamera.so && ls -la libGMCamera.so
echo "needs:"; readelf -d libGMCamera.so | grep NEEDED; readelf --version-info libGMCamera.so | grep -oE "GLIBC(XX)?_[0-9.]+" | sort -Vu | tail -4 | tr '\n' ' '; echo
echo "exported that should not be: $(nm -D --defined-only libGMCamera.so | grep -vcE "__EXT_NATIVE__|GMExtensionInitialise|gmcamera_get_frame_api")"
cd source
for S in "" ${SANITIZERS:-}; do   # SANITIZERS="address thread" for all three: slow
    jammy bash -c "cmake -G Ninja -S tests -B build-test$S -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ -DSANITIZE=$S && cmake --build build-test$S -j4" </dev/null > ~/Github/GMCamera/linux_test.log 2>&1 || { echo "TEST BUILD FAILED $S"; grep -E "error|FAILED" ~/Github/GMCamera/linux_test.log | head -20; continue; }
    echo "== engine test ${S:-plain}"; (cd /tmp && jammy ~/Github/GMCamera/source/GMCamera_gml/extensions/GMCamera/source/build-test$S/core_test </dev/null 2>&1 | tail -6)
done
cc -Wall -Wextra -o /tmp/gmcamera_find ~/Github/GMCamera/tools/handoff/find_api.c -ldl && /tmp/gmcamera_find ~/Github/GMCamera/source/GMCamera_gml/extensions/GMCamera/libGMCamera.so; rm -f /tmp/gmcamera_find
