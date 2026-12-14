#!/bin/bash
# Laptop (Git Bash): sends the project (with the built libGMCamera.dylib) to the Mac mini and runs the autotest there;
# the log and the screenshots come back to out/mac.   bash tools/mac/run_mac_remote.sh
set -u
cd "$(dirname "$0")/../.."
tar czf - --exclude=source/GMCamera_gml/extensions/GMCamera/source/{out,third_party} --exclude='*.dll' --exclude=AndroidSource/libs tools/mac source/GMCamera_gml | \
  ssh -o BatchMode=yes macmini 'mkdir -p ~/Github/GMCamera && cd ~/Github/GMCamera && rm -rf source/GMCamera_gml/{objects,rooms,scripts,shaders,datafiles,options} && tar xzf - 2>/dev/null && bash tools/mac/run_mac.sh' 2>&1 | grep -v '^\*\*'
mkdir -p out/mac && scp -q -o BatchMode=yes 'macmini:/tmp/gmx_gmcamera/out/*' out/mac/; ls out/mac
