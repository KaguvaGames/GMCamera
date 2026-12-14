#!/bin/bash
# Laptop (Git Bash): sends the project to the Windows PC, builds it there with Igor, runs the autotest in the desktop
# session and brings the log and the screenshots back to out/windows.   bash tools/windows/run_windows.sh
set -u
cd "$(dirname "$0")/../.."
tar cf - --exclude=source/GMCamera_gml/extensions/GMCamera/source/build --exclude=third_party tools/windows source/GMCamera_gml | \
  ssh -o BatchMode=yes windowspc 'cmd /c "cd /d C:\gmx\gmcamera & (if exist run rmdir /s /q run) & mkdir run & cd run & tar xf -"' 2>&1 | grep -v '^\*\*'
ssh -o BatchMode=yes windowspc 'powershell -NoProfile -ExecutionPolicy Bypass -File C:\gmx\gmcamera\run\tools\windows\task.ps1' 2>&1 | grep -v '^\*\*'
mkdir -p out/windows && scp -q -o BatchMode=yes 'windowspc:C:/gmx/gmcamera/work/out/*' out/windows/ 2>/dev/null; ls out/windows
