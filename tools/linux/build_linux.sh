#!/bin/bash
# Laptop (Git Bash): builds libGMCamera.so and the engine's test on the Linux VM, inside its Ubuntu 22.04 area ("jammy"),
# so the library also loads on 22.04; brings the library back.   bash tools/linux/build_linux.sh
#     NO_LIBS=1: the third party sources are there already
set -eu
cd "$(dirname "$0")/../.."
X=source/GMCamera_gml/extensions/GMCamera
EX=(--exclude="$X/source/out" --exclude="$X/source/build*" --exclude=third_party/SDL/test --exclude=third_party/SDL/docs)
[ -n "${NO_LIBS:-}" ] && EX+=(--exclude="$X/source/third_party")
tar cf - "${EX[@]}" $X/source tools/handoff tools/linux | ssh -o BatchMode=yes ubuntuvm 'mkdir -p ~/Github/GMCamera && cd ~/Github/GMCamera && tar xf - 2>/dev/null'
# detached: the build goes on when the connection drops (it goes through two machines)
ssh -o BatchMode=yes ubuntuvm 'cd ~/Github/GMCamera && rm -f on_vm.out && (setsid nohup bash tools/linux/on_vm.sh > on_vm.out 2>&1 </dev/null; echo END >> on_vm.out) >/dev/null 2>&1 &'
until ssh -o BatchMode=yes ubuntuvm 'grep -q "^END" ~/Github/GMCamera/on_vm.out' 2>/dev/null; do sleep 15; done
ssh -o BatchMode=yes ubuntuvm 'cat ~/Github/GMCamera/on_vm.out'
scp -q -o BatchMode=yes ubuntuvm:Github/GMCamera/$X/libGMCamera.so $X/
ls -la $X/libGMCamera.so
