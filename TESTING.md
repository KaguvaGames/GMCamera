# Testing GMCamera

## The autotest

The `Autotest` configuration starts the checks by itself (`rm_dc_tests`; in the demo: "Run the checks"). It uses the
made-up test cameras, so it needs no webcam, and **it never turns a real camera on** unless you ask (environment variable
`GMCAM_REAL=1`, or `?real=1` in a browser: it then opens the default camera and saves a photo). It writes `GMCAM: ...` to the
console and `gmcamera_autotest_log.txt` to the save folder, then takes a screenshot of the live page and of all the test
cameras at once.

What it covers: wrong arguments and their callbacks; the picture's colours and orientation from the camera to the
screen (mirrored, turned, `Contain` / `Cover` / `Stretch`, lost surfaces); pausing; frame numbers and statistics; pixels
into a buffer; QR and EAN-13 from a buffer and from the live picture, with their corners; controls; photos as JPEG and
PNG; three cameras at once; a camera that is in use; unplugging and plugging in; shutdown with work still running; a
60 fps camera's cost; opening and closing ten times.

| Where | Command |
|---|---|
| Windows | `bash tools/windows/run_windows.sh` (builds and runs on the Windows PC), or `tools/windows/run.ps1` on the machine itself |
| macOS | `bash tools/mac/run_mac_remote.sh`, or `tools/mac/run_mac.sh` on the Mac |
| HTML5 | `bash tools/web/run_web.sh`: headless Edge, also with Edge's own made-up camera through `getUserMedia` |
| HTML5, `BarcodeDetector` | `PLAN=tools/web/plan_detector.json bash tools/web/run_web.sh`. Edge and Chrome on Windows have none, so the normal run reads codes with ZXing; this one puts a stand-in with the same interface in the page, which also fails once to check the way back to ZXing |
| HTML5 speed | `GPU=1 bash tools/web/run_web.sh`: draws on the graphics card. Headless Edge then gives a WebGL page no video from its made-up camera (plain JavaScript gets none either), so the four `getUserMedia` checks fail there; the other 114 count |
| Linux | `bash tools/linux/run_linux.sh` (on the VM); `REAL=1` also opens the kernel's made-up V4L2 webcam |
| iOS, build only | `bash tools/mac/build_ios_app.sh` on the Mac: links the demo app and checks that GMCamera is really in it |
| The hand-off from outside | `tools/windows/find_api.ps1`; on macOS and Linux `cc tools/handoff/find_api.c -ldl` and run it with the full path of the library |
| Android | `tools/android/build_android.ps1 -Config Autotest`, then install the APK. `-Real` starts with the phone's real camera (a person answers the permission question; the camera shows on screen for up to 45 s to read a QR code) |
| The C++ engine alone | `bash tools/mac/core_test.sh` (also with the address and thread sanitizers) |

## By hand, with real cameras

Real phones (by a person): the iPhone 13 (2026-12-13: live picture looked at, right) and the Pixel 9 (2026-12-22: Allow tapped,
back camera frames, size, fps and a photo checked by the autotest). Not yet: real webcams on computers, a QR code
held up to a real camera, "Don't allow" on a phone. (An early autotest opened the Windows PC's webcam by mistake:
it gave an upright 640 x 480 picture with natural colours. The autotest can't do that any more.) In the demo, with "Test cameras" off:

1. **Every platform:** the first camera opens, the picture is upright and not stretched; text held up to a front camera
   reads reversed, and the right way round with "Mirror: off"; scan a QR code and a barcode, the frames sit on them;
   take a photo.
2. **Windows, macOS, Linux:** unplug a USB camera while it runs (the page says `Disconnected`), plug it back in. Open a
   camera that another program is using.
3. **Android, iOS:** turn the phone through all four sides; the picture stays upright. Torch, zoom, brighter / darker,
   tap to focus. Go to the home screen and come back (interrupted, then resumed). Refuse the permission, then open again.
   "All at once" with the front and back cameras.
4. **iOS, newest iPhones and iPads with the front camera on the long side:** check the front camera's rotation.
5. **HTML5 on a phone, over https:** the same as 1 and 3. Safari too: it has no `BarcodeDetector`, so it uses ZXing.
