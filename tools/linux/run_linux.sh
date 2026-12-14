#!/bin/bash
# Laptop (Git Bash): runs the autotest in the desktop of the Linux VM; the log and the screenshots come to out/linux.
#     bash tools/linux/run_linux.sh           only GMCamera's test cameras
#     REAL=1 bash tools/linux/run_linux.sh    also a camera of the kernel: "vivid", its made-up V4L2 webcam, loaded for the
#                                             test and removed after it
# GM_LINUX: a script that compiles the project for Linux and copies it to the VM's ~/run
set -u
cd "$(dirname "$0")/../.."
[ -n "${NO_BUILD:-}" ] || bash "${GM_LINUX:?set it to your script that builds a GameMaker project for Linux}" source/GMCamera_gml/GMCamera.yyp gmcamera Autotest || exit 1
if [ -n "${REAL:-}" ]; then
    # never with another camera there: it could be somebody's webcam
    ssh -o BatchMode=yes ubuntuvm 'if ls /dev/video* >/dev/null 2>&1; then echo "the VM has a camera already: stopping"; exit 3; fi
        sudo -n modprobe vivid n_devs=1 num_inputs=1 input_types=0 node_types=0x1 && sleep 2 && ls -l /dev/video*' 2>&1 | grep -v '^\*\*'
    [ "${PIPESTATUS[0]}" = 0 ] || exit 1
fi
ssh -o BatchMode=yes ubuntuvm "LXRUN_TIMEOUT=200 lxrun gmcamera ${REAL:+GMCAM_REAL=1}" 2>&1 | grep -v '^\*\*' | tail -150
if [ -n "${REAL:-}" ]; then   # again and again: the connection sometimes drops, and the driver must not stay
    for _ in 1 2 3 4 5; do ssh -o BatchMode=yes ubuntuvm 'sudo -n modprobe -r vivid; ! ls /dev/video* 2>/dev/null' 2>/dev/null && { echo "vivid removed"; break; }; sleep 5; done
fi
mkdir -p out/linux && scp -q -o BatchMode=yes 'ubuntuvm:.config/GMCamera/gmcamera_autotest*' out/linux/ 2>/dev/null; ls out/linux
