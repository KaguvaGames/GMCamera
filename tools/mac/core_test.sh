#!/bin/bash
# Laptop (Git Bash): builds and runs the engine's test on the Mac mini (no GameMaker, no camera).
#     bash tools/mac/core_test.sh [thread|address]
set -eu
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; X='source/GMCamera_gml/extensions/GMCamera/source'; B="build-test${1:-}"
cd "$ROOT"
tar czf - $X/src $X/include $X/tests $X/third_party/zxing | ssh -o BatchMode=yes macmini "export PATH=\$HOME/tools/bin:\$PATH; mkdir -p ~/Github/GMCamera && cd ~/Github/GMCamera && rm -rf $X/src/core $X/third_party/zxing && tar xzf - 2>/dev/null; cd $X && cmake -G Ninja -S tests -B $B -DCMAKE_BUILD_TYPE=Release -DSANITIZE=${1:-} >/dev/null && cmake --build $B -j4 -- -k 0 2>&1 | grep -E 'error|warning: |FAILED' | head -60; cd /tmp && ~/Github/GMCamera/$X/$B/core_test"
